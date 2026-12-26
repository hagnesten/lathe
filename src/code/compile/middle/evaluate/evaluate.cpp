#include "code/compile/middle/evaluate/evaluate.h"
#include "code/compile/middle/library/library.h"
#include "code/compile/middle/optimize/optimize.h"
#include "code/compile/middle/long_reals/long_reals.h"
#include "code/compile/middle/wide/wide.h"

bool code::evaluate_fail ( evaluate_state& s, const char* message ) {

	if ( s.why.empty ( ) )
		s.why.add ( message );

	return false;

}

bool code::evaluate_step ( evaluate_state& s ) {

	return ++s.steps <= EVALUATE_MOST_STEPS || evaluate_fail ( s, "takes more than 50 million steps" );

}

int32_t code::evaluate_region_add ( evaluate_state& s, int64_t size, bool writable ) {

	if ( size < 0 || s.bytes + size > EVALUATE_MOST_BYTES )
		return -1;

	s.bytes += size;

	evaluate_region& made = s.regions.emplace ( );

	made.bytes.fill ( static_cast < int32_t > ( size ), 0 );
	made.writable = writable;

	return s.regions.count ( ) - 1;

}

bool code::evaluate_symbol ( evaluate_state& s, int32_t symbol, evaluate_value& out ) {

	out = evaluate_value ( );

	if ( symbol < 0 || symbol >= s.module->symbols.count ( ) )
		return evaluate_fail ( s, "names a symbol that does not exist" );

	if ( s.module->symbols [ symbol ].kind == ir_symbol_kind::FUNCTION ) {

		out.function = symbol;

		return true;

	}

	while ( s.symbol_regions.count ( ) < s.module->symbols.count ( ) )
		s.symbol_regions.push ( -1 );

	if ( s.symbol_regions [ symbol ] < 0 ) {

		const ir_symbol& one = s.module->symbols [ symbol ];

		if ( !one.defined || one.kind != ir_symbol_kind::READ_ONLY ) {

			out.region = evaluate_region_add ( s, 0, false );
			s.regions [ out.region ].readable = false;
			s.symbol_regions [ symbol ] = out.region;

			return true;

		}

		int64_t size = one.size > one.bytes.count ( ) ? one.size : one.bytes.count ( );
		int32_t region = evaluate_region_add ( s, size, false );

		if ( region < 0 )
			return evaluate_fail ( s, "needs more memory than a constant evaluation may use" );

		for ( int32_t i = 0; i < s.module->symbols [ symbol ].bytes.count ( ); i++ )
			s.regions [ region ].bytes [ i ] = s.module->symbols [ symbol ].bytes [ i ];

		s.symbol_regions [ symbol ] = region;

		for ( int32_t r = 0; r < s.module->symbols [ symbol ].relocations.count ( ); r++ ) {

			const ir_relocation moved = s.module->symbols [ symbol ].relocations [ r ];
			evaluate_value target;

			if ( moved.symbol < 0 || moved.symbol >= s.module->symbols.count ( ) )
				continue;

			if ( s.module->symbols [ moved.symbol ].kind == ir_symbol_kind::FUNCTION ) {

				s.regions [ region ].tag_offsets.push ( moved.offset );
				s.regions [ region ].tag_regions.push ( -2 - moved.symbol );

				continue;

			}

			if ( !evaluate_symbol ( s, moved.symbol, target ) )
				return false;

			s.regions [ region ].tag_offsets.push ( moved.offset );
			s.regions [ region ].tag_regions.push ( target.region );

			for ( int32_t b = 0; b < 8 && moved.offset + b < s.regions [ region ].bytes.count ( ); b++ )
				s.regions [ region ].bytes [ static_cast < int32_t > ( moved.offset + b ) ] = static_cast < uint8_t > ( static_cast < uint64_t > ( target.bits + moved.addend ) >> ( b * 8 ) );

		}

	}

	out.region = s.symbol_regions [ symbol ];
	out.bits = s.module->symbols [ symbol ].head;

	return true;

}

bool code::evaluate_reach ( evaluate_state& s, const evaluate_value& address, int64_t size, bool writing ) {

	if ( address.region < 0 )
		return evaluate_fail ( s, address.bits == 0 && address.function < 0 ? "reads or writes through a null pointer" : "reads or writes memory that is not an object" );

	if ( s.regions [ address.region ].freed )
		return evaluate_fail ( s, "reads or writes memory after delete" );

	if ( !s.regions [ address.region ].readable )
		return evaluate_fail ( s, writing ? "changes a global" : "reads a global that is not a constant" );

	if ( address.bits < 0 || address.bits + size > s.regions [ address.region ].bytes.count ( ) )
		return evaluate_fail ( s, "reads or writes outside an object" );

	if ( writing && !s.regions [ address.region ].writable )
		return evaluate_fail ( s, "changes a constant" );

	return true;

}

bool code::evaluate_load ( evaluate_state& s, const evaluate_value& address, ir_type type, evaluate_value& out ) {

	int32_t size = ir_size ( type );

	out = evaluate_value ( );

	if ( !evaluate_reach ( s, address, size, false ) )
		return false;

	const evaluate_region& from = s.regions [ address.region ];
	uint64_t raw = 0;

	if ( size == 16 ) {

		stock::bytes_copy ( &out.bits, from.bytes.data ( ) + address.bits, 8 );
		stock::bytes_copy ( &out.high, from.bytes.data ( ) + address.bits + 8, 8 );

		return true;

	}

	for ( int32_t i = 0; i < size; i++ )
		raw |= static_cast < uint64_t > ( from.bytes [ static_cast < int32_t > ( address.bits + i ) ] ) << ( i * 8 );

	out.bits = ir_is_float ( type ) ? static_cast < int64_t > ( raw ) : optimize_wrap ( type, static_cast < int64_t > ( raw ) );

	if ( size != 8 )
		return true;

	for ( int32_t i = 0; i < from.tag_offsets.count ( ); i++ ) {

		if ( from.tag_offsets [ i ] != address.bits )
			continue;

		if ( from.tag_regions [ i ] <= -2 )
			out.function = -2 - from.tag_regions [ i ];
		else
			out.region = from.tag_regions [ i ];

	}

	return true;

}

bool code::evaluate_store ( evaluate_state& s, const evaluate_value& address, ir_type type, const evaluate_value& value ) {

	int32_t size = ir_size ( type );

	if ( !evaluate_reach ( s, address, size, true ) )
		return false;

	evaluate_region& into = s.regions [ address.region ];
	uint64_t raw = static_cast < uint64_t > ( value.bits );

	for ( int32_t i = 0; i < size; i++ )
		into.bytes [ static_cast < int32_t > ( address.bits + i ) ] = static_cast < uint8_t > ( ( i < 8 ? raw : static_cast < uint64_t > ( value.high ) ) >> ( i % 8 * 8 ) );

	for ( int32_t i = into.tag_offsets.count ( ) - 1; i >= 0; i-- ) {

		if ( into.tag_offsets [ i ] + 8 <= address.bits || into.tag_offsets [ i ] >= address.bits + size )
			continue;

		into.tag_offsets.remove ( i );
		into.tag_regions.remove ( i );

	}

	if ( size == 8 && ( value.region >= 0 || value.function >= 0 ) ) {

		into.tag_offsets.push ( address.bits );
		into.tag_regions.push ( value.region >= 0 ? value.region : -2 - value.function );

	}

	return true;

}

void code::evaluate_leave ( evaluate_state& s, const evaluate_value& from, int64_t size ) {

	s.returned.clear ( );

	for ( int64_t at = 0; at < size; at += 8 ) {

		evaluate_value here = from;

		here.bits += at;
		evaluate_load ( s, here, size - at < 8 ? ir_type::I32 : ir_type::I64, s.returned.emplace ( ) );

	}

}

bool code::evaluate_arrive ( evaluate_state& s, const evaluate_value& to, int64_t size ) {

	for ( int32_t i = 0; i < s.returned.count ( ); i++ ) {

		evaluate_value here = to;

		here.bits += i * 8;

		if ( !evaluate_store ( s, here, size - i * 8 < 8 ? ir_type::I32 : ir_type::I64, s.returned [ i ] ) )
			return false;

	}

	return true;

}

bool code::evaluate_copy ( evaluate_state& s, const evaluate_value& to, const evaluate_value& from, int64_t size, bool zero ) {

	if ( !evaluate_reach ( s, to, size, true ) || ( !zero && !evaluate_reach ( s, from, size, false ) ) )
		return false;

	stock::list < uint8_t > bytes;
	stock::list < int64_t > offsets;
	stock::list < int32_t > regions;

	if ( zero ) {

		bytes.fill ( static_cast < int32_t > ( size ), 0 );

	} else {

		const evaluate_region& source = s.regions [ from.region ];

		bytes.add ( source.bytes.data ( ) + from.bits, static_cast < int32_t > ( size ) );

		for ( int32_t i = 0; i < source.tag_offsets.count ( ); i++ ) {

			if ( source.tag_offsets [ i ] < from.bits || source.tag_offsets [ i ] + 8 > from.bits + size )
				continue;

			offsets.push ( source.tag_offsets [ i ] - from.bits + to.bits );
			regions.push ( source.tag_regions [ i ] );

		}

	}

	evaluate_region& target = s.regions [ to.region ];

	for ( int32_t i = 0; i < bytes.count ( ); i++ )
		target.bytes [ static_cast < int32_t > ( to.bits + i ) ] = bytes [ i ];

	for ( int32_t i = target.tag_offsets.count ( ) - 1; i >= 0; i-- ) {

		if ( target.tag_offsets [ i ] + 8 <= to.bits || target.tag_offsets [ i ] >= to.bits + size )
			continue;

		target.tag_offsets.remove ( i );
		target.tag_regions.remove ( i );

	}

	for ( int32_t i = 0; i < offsets.count ( ); i++ ) {

		target.tag_offsets.push ( offsets [ i ] );
		target.tag_regions.push ( regions [ i ] );

	}

	return true;

}

bool code::evaluate_long ( evaluate_state& s, const ir_instruction& one, ir_type operand, const evaluate_value& a, const evaluate_value& b, evaluate_value& out ) {

	ir_type type = one.type;
	bool whole = one.op == ir_op::INT_TO_FLOAT_S || one.op == ir_op::INT_TO_FLOAT_U;
	const long_real left = whole ? long_real ( ) : long_reals_read ( operand, a.bits, a.high );
	long_real made;

	out = evaluate_value ( );

	if ( one.op >= ir_op::FADD && one.op <= ir_op::FDIV ) {

		made = long_reals_made ( one.op, left, long_reals_read ( operand, b.bits, b.high ) );

	} else if ( ir_is_compare ( one.op ) ) {

		out.bits = long_reals_holds ( one.op, left, long_reals_read ( operand, b.bits, b.high ) ) ? 1 : 0;

		return true;

	} else if ( whole ) {

		int64_t value = operand == ir_type::I64 ? a.bits : optimize_wrap ( operand, a.bits );
		bool negative = one.op == ir_op::INT_TO_FLOAT_S && value < 0;
		uint64_t mask = one.op == ir_op::INT_TO_FLOAT_U && operand == ir_type::I32 ? 0xFFFFFFFFull : ~0ull;

		made = long_reals_whole ( negative ? 0ull - static_cast < uint64_t > ( value ) : static_cast < uint64_t > ( value ) & mask, negative );

	} else if ( one.op == ir_op::FLOAT_TO_INT_S || one.op == ir_op::FLOAT_TO_INT_U ) {

		if ( !long_reals_fits ( left, ir_size ( type ), one.op == ir_op::FLOAT_TO_INT_S ) )
			return evaluate_fail ( s, "converts a floating value that does not fit its integer type" );

		out.bits = optimize_wrap ( type, long_reals_trim ( left, ir_size ( type ), one.op == ir_op::FLOAT_TO_INT_S ) );

		return true;

	} else {

		made = one.op == ir_op::FNEG ? long_reals_opposite ( left ) : one.op == ir_op::FSQRT ? long_reals_root ( left ) : left;

	}

	long_reals_write ( type, made, out.bits, out.high );

	return true;

}

bool code::evaluate_arithmetic ( evaluate_state& s, const ir_instruction& one, ir_type operand, const evaluate_value& a, const evaluate_value& b, evaluate_value& out ) {

	ir_type type = one.type;
	bool pointers = a.region >= 0 || b.region >= 0 || a.function >= 0 || b.function >= 0;

	out = evaluate_value ( );

	if ( pointers ) {

		if ( one.op == ir_op::ADD && ( a.region < 0 || b.region < 0 ) && a.function < 0 && b.function < 0 ) {

			out.region = a.region >= 0 ? a.region : b.region;
			out.bits = a.bits + b.bits;

			return true;

		}

		if ( one.op == ir_op::SUB && a.region >= 0 && b.region < 0 && b.function < 0 ) {

			out.region = a.region;
			out.bits = a.bits - b.bits;

			return true;

		}

		if ( one.op == ir_op::SUB && a.region >= 0 && a.region == b.region ) {

			out.bits = a.bits - b.bits;

			return true;

		}

		if ( one.op == ir_op::EQ || one.op == ir_op::NE ) {

			bool same = a.region == b.region && a.function == b.function && a.bits == b.bits;

			out.bits = ( one.op == ir_op::EQ ) == same ? 1 : 0;

			return true;

		}

		if ( ir_is_compare ( one.op ) && a.region >= 0 && a.region == b.region ) {

			int64_t x = a.bits;
			int64_t y = b.bits;
			bool truth = one.op == ir_op::LT_S || one.op == ir_op::LT_U ? x < y : one.op == ir_op::LE_S || one.op == ir_op::LE_U ? x <= y : one.op == ir_op::GT_S || one.op == ir_op::GT_U ? x > y : x >= y;

			out.bits = truth ? 1 : 0;

			return true;

		}

		return evaluate_fail ( s, "does arithmetic on pointers that a constant expression cannot" );

	}

	if ( one.op >= ir_op::FADD && one.op <= ir_op::FDIV ) {

		double x = optimize_real ( type, a.bits );
		double y = optimize_real ( type, b.bits );
		out.bits = optimize_bits ( type, optimize_real_made ( one.op, x, y ) );

		return true;

	}

	if ( one.op >= ir_op::FEQ && one.op <= ir_op::FGE ) {

		double x = optimize_real ( operand, a.bits );
		double y = optimize_real ( operand, b.bits );
		bool truth = one.op == ir_op::FEQ ? x == y : one.op == ir_op::FNE ? x != y : one.op == ir_op::FLT ? x < y : one.op == ir_op::FLE ? x <= y : one.op == ir_op::FGT ? x > y : x >= y;

		out.bits = truth ? 1 : 0;

		return true;

	}

	if ( ir_is_compare ( one.op ) ) {

		bool full = operand == ir_type::I64;
		int64_t sa = full ? a.bits : optimize_wrap ( operand, a.bits );
		int64_t sb = full ? b.bits : optimize_wrap ( operand, b.bits );
		uint64_t mask = full ? ~0ull : operand == ir_type::I32 ? 0xFFFFFFFFull : operand == ir_type::I16 ? 0xFFFFull : 0xFFull;
		uint64_t ua = static_cast < uint64_t > ( sa ) & mask;
		uint64_t ub = static_cast < uint64_t > ( sb ) & mask;
		bool truth = false;

		switch ( one.op ) {

			case ir_op::EQ: truth = ua == ub; break;
			case ir_op::NE: truth = ua != ub; break;
			case ir_op::LT_S: truth = sa < sb; break;
			case ir_op::LE_S: truth = sa <= sb; break;
			case ir_op::GT_S: truth = sa > sb; break;
			case ir_op::GE_S: truth = sa >= sb; break;
			case ir_op::LT_U: truth = ua < ub; break;
			case ir_op::LE_U: truth = ua <= ub; break;
			case ir_op::GT_U: truth = ua > ub; break;
			default: truth = ua >= ub; break;

		}

		out.bits = truth ? 1 : 0;

		return true;

	}

	bool wide = type == ir_type::I64;
	uint64_t ua = wide ? static_cast < uint64_t > ( a.bits ) : static_cast < uint32_t > ( a.bits );
	uint64_t ub = wide ? static_cast < uint64_t > ( b.bits ) : static_cast < uint32_t > ( b.bits );
	int64_t sa = wide ? a.bits : static_cast < int32_t > ( a.bits );
	int64_t sb = wide ? b.bits : static_cast < int32_t > ( b.bits );
	uint64_t bits = wide ? 63 : 31;
	int64_t result = 0;

	switch ( one.op ) {

		case ir_op::ADD: result = static_cast < int64_t > ( ua + ub ); break;
		case ir_op::SUB: result = static_cast < int64_t > ( ua - ub ); break;
		case ir_op::MUL: result = static_cast < int64_t > ( ua * ub ); break;
		case ir_op::AND: result = static_cast < int64_t > ( ua & ub ); break;
		case ir_op::OR: result = static_cast < int64_t > ( ua | ub ); break;
		case ir_op::XOR: result = static_cast < int64_t > ( ua ^ ub ); break;
		case ir_op::SHL: result = static_cast < int64_t > ( ua << ( ub & bits ) ); break;
		case ir_op::SHR_U: result = static_cast < int64_t > ( ua >> ( ub & bits ) ); break;
		case ir_op::SHR_S: result = sa >> ( ub & bits ); break;
		case ir_op::MUL_HIGH_S:
		case ir_op::MUL_HIGH_U: result = optimize_high ( one.op == ir_op::MUL_HIGH_S, a.bits, b.bits ); break;
		case ir_op::DIV_S:
		case ir_op::DIV_U:
		case ir_op::REM_S:
		case ir_op::REM_U:

			if ( ub == 0 )
				return evaluate_fail ( s, "divides by zero" );

			if ( ( one.op == ir_op::DIV_S || one.op == ir_op::REM_S ) && sb == -1 && sa == ( wide ? static_cast < int64_t > ( 0x8000000000000000ull ) : -2147483648ll ) )
				return evaluate_fail ( s, "divides the smallest integer by -1" );

			result = one.op == ir_op::DIV_U ? static_cast < int64_t > ( ua / ub ) : one.op == ir_op::REM_U ? static_cast < int64_t > ( ua % ub ) : one.op == ir_op::DIV_S ? sa / sb : sa % sb;

			break;

		default:

			return evaluate_fail ( s, "uses an operation that cannot run at compile time" );

	}

	out.bits = optimize_wrap ( type, result );

	return true;

}

bool code::evaluate_convert ( evaluate_state& s, const ir_instruction& one, ir_type operand, const evaluate_value& a, evaluate_value& out ) {

	ir_type type = one.type;
	uint64_t mask = operand == ir_type::I64 ? ~0ull : operand == ir_type::I32 ? 0xFFFFFFFFull : operand == ir_type::I16 ? 0xFFFFull : operand == ir_type::B ? 1ull : 0xFFull;

	out = evaluate_value ( );

	if ( a.region >= 0 || a.function >= 0 ) {

		if ( one.op == ir_op::BITS || ( ( one.op == ir_op::EXTEND_U || one.op == ir_op::TRUNCATE ) && type == ir_type::I64 ) ) {

			out = a;

			return true;

		}

		return evaluate_fail ( s, "turns a pointer into a number" );

	}

	switch ( one.op ) {

		case ir_op::EXTEND_S:

			out.bits = optimize_wrap ( type, optimize_wrap ( operand, a.bits ) );

			return true;

		case ir_op::EXTEND_U:

			out.bits = optimize_wrap ( type, static_cast < int64_t > ( static_cast < uint64_t > ( a.bits ) & mask ) );

			return true;

		case ir_op::TRUNCATE:

			out.bits = optimize_wrap ( type, a.bits );

			return true;

		case ir_op::NEG:

			out.bits = optimize_wrap ( type, static_cast < int64_t > ( 0ull - static_cast < uint64_t > ( a.bits ) ) );

			return true;

		case ir_op::NOT:

			out.bits = optimize_wrap ( type, ~a.bits );

			return true;

		case ir_op::FNEG:

			out.bits = type == ir_type::F32 ? static_cast < int64_t > ( static_cast < uint32_t > ( a.bits ) ^ 0x80000000u ) : static_cast < int64_t > ( static_cast < uint64_t > ( a.bits ) ^ 0x8000000000000000ull );

			return true;

		case ir_op::INT_TO_FLOAT_S: {

			int64_t value = optimize_wrap ( operand, a.bits );

			if ( type == ir_type::F32 ) {

				float single = static_cast < float > ( value );

				out.bits = optimize_bits ( type, static_cast < double > ( single ) );

			} else {

				out.bits = optimize_bits ( type, static_cast < double > ( value ) );

			}

			return true;

		}

		case ir_op::INT_TO_FLOAT_U: {

			uint64_t value = static_cast < uint64_t > ( a.bits ) & mask;

			if ( type == ir_type::F32 ) {

				float single = static_cast < float > ( value );

				out.bits = optimize_bits ( type, static_cast < double > ( single ) );

			} else {

				out.bits = optimize_bits ( type, static_cast < double > ( value ) );

			}

			return true;

		}

		case ir_op::FLOAT_TO_INT_S:
		case ir_op::FLOAT_TO_INT_U: {

			double value = optimize_real ( operand, a.bits );
			int32_t size = ir_size ( type );
			bool is_signed = one.op == ir_op::FLOAT_TO_INT_S;
			double low = is_signed ? -( static_cast < double > ( 1ull << ( size * 8 - 1 ) ) ) : -1.0;
			double high = is_signed ? static_cast < double > ( 1ull << ( size * 8 - 1 ) ) : size == 8 ? 18446744073709551616.0 : static_cast < double > ( 1ull << ( size * 8 ) );

			if ( !( value > low - 1.0 && value < high ) || ( is_signed && value <= low - 1.0 ) )
				return evaluate_fail ( s, "converts a floating value that does not fit its integer type" );

			if ( is_signed )
				out.bits = optimize_wrap ( type, static_cast < int64_t > ( value ) );
			else
				out.bits = optimize_wrap ( type, static_cast < int64_t > ( static_cast < uint64_t > ( value ) ) );

			return true;

		}

		case ir_op::FSQRT:

			out.bits = optimize_bits ( type, __builtin_sqrt ( optimize_real ( type, a.bits ) ) );

			return true;

		case ir_op::COUNT_LEADING:
		case ir_op::COUNT_TRAILING:
		case ir_op::COUNT_ONES:
		case ir_op::REVERSE_BYTES:
		case ir_op::REVERSE_BITS:

			return optimize_count ( one.op, type, a.bits, out.bits ) || evaluate_fail ( s, "counts the zero bits of 0" );

		case ir_op::FLOAT_WIDEN:
		case ir_op::FLOAT_NARROW:

			out.bits = optimize_bits ( type, optimize_real ( operand, a.bits ) );

			return true;

		case ir_op::BITS:

			out.bits = ir_is_float ( type ) ? static_cast < int64_t > ( static_cast < uint64_t > ( a.bits ) & ( type == ir_type::F32 ? 0xFFFFFFFFull : ~0ull ) ) : optimize_wrap ( type, a.bits );

			return true;

		default:

			return evaluate_fail ( s, "uses an operation that cannot run at compile time" );

	}

}

bool code::evaluate_memory ( evaluate_state& s, ir_memory role, const evaluate_value* arguments, evaluate_value& result ) {

	const evaluate_value given = arguments [ 0 ];

	result = role == ir_memory::PLACES ? arguments [ 1 ] : evaluate_value ( );

	if ( role == ir_memory::PLACES )
		return true;

	if ( role == ir_memory::TAKES || role == ir_memory::TAKES_ROW ) {

		result.region = evaluate_region_add ( s, given.bits, true );

		if ( result.region < 0 )
			return evaluate_fail ( s, "needs more memory than a constant evaluation may use" );

		s.regions [ result.region ].taken = role;

		return true;

	}

	if ( given.region < 0 && given.function < 0 && given.bits == 0 )
		return true;

	if ( given.region < 0 || given.bits != 0 || s.regions [ given.region ].taken == ir_memory::NONE )
		return evaluate_fail ( s, "deletes something that new did not make" );

	if ( s.regions [ given.region ].freed )
		return evaluate_fail ( s, "deletes the same object twice" );

	if ( ( s.regions [ given.region ].taken == ir_memory::TAKES_ROW ) != ( role == ir_memory::GIVES_ROW ) )
		return evaluate_fail ( s, "mixes new and delete with new [ ] and delete [ ]" );

	s.bytes -= s.regions [ given.region ].bytes.count ( );
	s.regions [ given.region ].bytes.clear ( );
	s.regions [ given.region ].freed = true;

	return true;

}

bool code::evaluate_settled ( evaluate_state& s ) {

	for ( const evaluate_region& one : s.regions )
		if ( one.taken != ir_memory::NONE && !one.freed )
			return evaluate_fail ( s, "leaves an object from new that nothing deletes" );

	return true;

}

bool code::evaluate_call ( evaluate_state& s, int32_t symbol, const evaluate_value* arguments, int32_t count, evaluate_value& result ) {

	if ( symbol < 0 || symbol >= s.module->symbols.count ( ) )
		return evaluate_fail ( s, "calls something that is not a function" );

	if ( s.module->symbols [ symbol ].memory != ir_memory::NONE )
		return evaluate_memory ( s, s.module->symbols [ symbol ].memory, arguments, result );

	if ( s.prepare && !s.prepare ( s.context, symbol ) ) {

		if ( s.why.empty ( ) )
			s.why.add ( "calls " ).add ( s.module->symbols [ symbol ].shown ).add ( ", which is not constexpr" );

		return false;

	}

	int32_t function_index = s.module->symbols [ symbol ].function;

	if ( function_index < 0 ) {

		if ( s.why.empty ( ) )
			s.why.add ( "calls " ).add ( s.module->symbols [ symbol ].shown ).add ( ", whose body is not in this unit" );

		return false;

	}

	return evaluate_function ( s, function_index, arguments, count, result );

}

void code::evaluate_release ( evaluate_state& s, const ir_function& from, const stock::list < evaluate_value >& values ) {

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		if ( from.values [ v ].op != ir_op::SLOT )
			continue;

		s.bytes -= from.values [ v ].number;
		s.regions [ values [ v ].region ] = evaluate_region ( );

	}

}

int32_t code::evaluate_outgoing ( evaluate_state& s, const ir_function& from ) {

	int64_t size = 0;

	for ( const ir_instruction& one : from.values )
		if ( one.op == ir_op::OUTGOING && one.extra > size )
			size = one.extra;

	return size > 0 ? evaluate_region_add ( s, size, true ) : -1;

}

bool code::evaluate_function ( evaluate_state& s, int32_t function_index, const evaluate_value* arguments, int32_t count, evaluate_value& result ) {

	if ( s.depth >= EVALUATE_MOST_DEPTH )
		return evaluate_fail ( s, "calls deeper than 400 levels" );

	int32_t incoming = s.handed;

	s.handed = -1;
	s.depth++;
	wide_split ( *s.module, function_index );

	int32_t outgoing = evaluate_outgoing ( s, s.module->functions [ function_index ] );

	stock::list < evaluate_value > values;
	int32_t value_count = s.module->functions [ function_index ].values.count ( );

	for ( int32_t v = 0; v < value_count; v++ )
		values.push ( evaluate_value ( ) );

	for ( int32_t v = 0; v < value_count; v++ ) {

		const ir_instruction one = s.module->functions [ function_index ].values [ v ];

		if ( one.op == ir_op::CONSTANT ) {

			values [ v ].bits = ir_is_float ( one.type ) ? one.number : optimize_wrap ( one.type, one.number );

			values [ v ].high = one.extra;

		} else if ( one.op == ir_op::PARAMETER ) {

			if ( one.number >= count ) {

				s.depth--;

				return evaluate_fail ( s, "calls a function with too few arguments" );

			}

			values [ v ] = arguments [ one.number ];

		} else if ( one.op == ir_op::INCOMING || one.op == ir_op::OUTGOING ) {

			values [ v ].bits = one.number;
			values [ v ].region = one.op == ir_op::INCOMING ? incoming : outgoing;

		} else if ( one.op == ir_op::SYMBOL ) {

			if ( !evaluate_symbol ( s, static_cast < int32_t > ( one.number ), values [ v ] ) ) {

				s.depth--;

				return false;

			}

		} else if ( one.op == ir_op::SLOT ) {

			values [ v ].region = evaluate_region_add ( s, one.number, true );

			if ( values [ v ].region < 0 ) {

				s.depth--;

				return evaluate_fail ( s, "needs more memory than a constant evaluation may use" );

			}

		}

	}

	int32_t block = s.module->functions [ function_index ].entry;
	int32_t previous = -1;

	for ( ;; ) {

		int32_t next = -1;
		int32_t length = s.module->functions [ function_index ].blocks [ block ].code.count ( );

		for ( int32_t k = 0; k < length && next < 0; k++ ) {

			int32_t v = s.module->functions [ function_index ].blocks [ block ].code [ k ];
			const ir_instruction one = s.module->functions [ function_index ].values [ v ];
			ir_type operand = one.a >= 0 ? s.module->functions [ function_index ].values [ one.a ].type : ir_type::NONE;
			bool fine = true;

			if ( !evaluate_step ( s ) ) {

				s.depth--;

				return false;

			}

			switch ( one.op ) {

				case ir_op::NOP:

					break;

				case ir_op::PHI: {

					bool found = false;

					for ( int32_t i = 0; i < one.count && !found; i++ ) {

						if ( s.module->functions [ function_index ].operands [ one.first + i * 2 ] != previous )
							continue;

						values [ v ] = values [ s.module->functions [ function_index ].operands [ one.first + i * 2 + 1 ] ];
						found = true;

					}

					fine = found || evaluate_fail ( s, "reaches a value from a path it did not take" );

					break;

				}

				case ir_op::LOAD:

					fine = one.flags & IR_VOLATILE ? evaluate_fail ( s, "reads a volatile object" ) : evaluate_load ( s, values [ one.a ], one.type, values [ v ] );

					break;

				case ir_op::STORE:

					fine = evaluate_store ( s, values [ one.a ], s.module->functions [ function_index ].values [ one.b ].type, values [ one.b ] );

					break;

				case ir_op::COPY_MEMORY:

					fine = evaluate_copy ( s, values [ one.a ], values [ one.b ], one.number, false );

					break;

				case ir_op::ZERO_MEMORY:

					fine = evaluate_copy ( s, values [ one.a ], values [ one.a ], one.number, true );

					break;

				case ir_op::SELECT:

					values [ v ] = values [ one.a ].bits != 0 ? values [ one.b ] : values [ one.c ];

					break;

				case ir_op::COPY:

					values [ v ] = values [ one.a ];

					break;

				case ir_op::NEG:
				case ir_op::NOT:
				case ir_op::FNEG:
				case ir_op::FSQRT:
				case ir_op::COUNT_LEADING:
				case ir_op::COUNT_TRAILING:
				case ir_op::COUNT_ONES:
				case ir_op::REVERSE_BYTES:
				case ir_op::REVERSE_BITS:
				case ir_op::EXTEND_S:
				case ir_op::EXTEND_U:
				case ir_op::TRUNCATE:
				case ir_op::INT_TO_FLOAT_S:
				case ir_op::INT_TO_FLOAT_U:
				case ir_op::FLOAT_TO_INT_S:
				case ir_op::FLOAT_TO_INT_U:
				case ir_op::FLOAT_WIDEN:
				case ir_op::FLOAT_NARROW:
				case ir_op::BITS:

					if ( ir_is_long_real ( one.type ) || ir_is_long_real ( operand ) )
						fine = evaluate_long ( s, one, operand, values [ one.a ], evaluate_value ( ), values [ v ] );
					else
						fine = evaluate_convert ( s, one, operand, values [ one.a ], values [ v ] );

					break;

				case ir_op::CALL: {

					stock::list < evaluate_value > passed;

					for ( int32_t i = 0; i < one.count; i++ )
						passed.push ( values [ s.module->functions [ function_index ].operands [ one.first + i ] ] );

					int32_t callee = ( one.flags & IR_DIRECT ) ? static_cast < int32_t > ( one.number ) : values [ one.a ].function;
					evaluate_value made;

					s.handed = outgoing;
					fine = one.flags & IR_SUPPLIED ? library_call ( s, callee, passed.data ( ), made ) : callee >= 0 ? evaluate_call ( s, callee, passed.data ( ), passed.count ( ), made ) : evaluate_fail ( s, "calls through a pointer that is not a function" );
					values [ v ] = made;
					s.handed = -1;

					if ( fine && ( one.flags & IR_LONG_PAIR ) ) {

						fine = evaluate_arrive ( s, values [ one.c ], EVALUATE_LONG_PAIR );

					} else if ( fine && ( one.flags & IR_PIECES ) ) {

						fine = evaluate_arrive ( s, values [ one.c ], ir_returned_count ( one.flags ) * ir_returned_size ( one.flags ) );

					} else if ( fine && ( one.flags & IR_WIDE ) ) {

						evaluate_value upper = values [ one.c ];
						evaluate_value high;

						upper.bits += 8;
						high.bits = made.high;
						high.region = made.high_region;
						high.function = made.high_function;
						fine = evaluate_store ( s, values [ one.c ], ir_type::I64, made ) && evaluate_store ( s, upper, ir_type::I64, high );

					}

					break;

				}

				case ir_op::RETURN:

					result = one.a >= 0 ? values [ one.a ] : evaluate_value ( );

					if ( one.flags & IR_LONG_PAIR ) {

						evaluate_leave ( s, values [ one.a ], EVALUATE_LONG_PAIR );

					} else if ( one.flags & IR_PIECES ) {

						evaluate_leave ( s, values [ one.a ], ir_returned_count ( one.flags ) * ir_returned_size ( one.flags ) );

					} else if ( one.flags & IR_WIDE ) {

						evaluate_value upper = values [ one.a ];
						evaluate_value high;

						upper.bits += 8;
						evaluate_load ( s, values [ one.a ], ir_type::I64, result );
						evaluate_load ( s, upper, ir_type::I64, high );
						result.high = high.bits;
						result.high_region = high.region;
						result.high_function = high.function;

					}

					evaluate_release ( s, s.module->functions [ function_index ], values );

					if ( outgoing >= 0 ) {

						s.bytes -= s.regions [ outgoing ].bytes.count ( );
						s.regions [ outgoing ] = evaluate_region ( );

					}

					s.depth--;

					return true;

				case ir_op::JUMP:

					next = static_cast < int32_t > ( one.number );

					break;

				case ir_op::BRANCH:

					next = static_cast < int32_t > ( values [ one.a ].bits != 0 ? one.number : one.extra );

					break;

				case ir_op::EVALUATING:

					values [ v ].bits = 1;
					s.asked = true;

					break;

				case ir_op::TRAP:

					fine = evaluate_fail ( s, "leaves a function that returns a value without return" );

					break;

				default:

					if ( ir_is_long_real ( operand ) )
						fine = evaluate_long ( s, one, operand, values [ one.a ], values [ one.b ], values [ v ] );
					else if ( ( one.op >= ir_op::ADD && one.op <= ir_op::SHR_S ) || ( one.op >= ir_op::FADD && one.op <= ir_op::FDIV ) || one.op == ir_op::MUL_HIGH_S || one.op == ir_op::MUL_HIGH_U || ir_is_compare ( one.op ) )
						fine = evaluate_arithmetic ( s, one, operand, values [ one.a ], values [ one.b ], values [ v ] );
					else
						fine = evaluate_fail ( s, "uses an operation that cannot run at compile time" );

					break;

			}

			if ( !fine ) {

				s.depth--;

				return false;

			}

		}

		if ( next < 0 ) {

			s.depth--;

			return evaluate_fail ( s, "falls off the end of a block" );

		}

		previous = block;
		block = next;

	}

}