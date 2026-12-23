#include "code/compile/middle/optimize/optimize.h"
#include "code/compile/middle/ssa/ssa.h"
#include "stock/memory/bytes/bytes.h"

int64_t code::optimize_wrap ( ir_type type, int64_t number ) {

	switch ( type ) {

		case ir_type::B: return number != 0 ? 1 : 0;
		case ir_type::I8: return static_cast < int64_t > ( static_cast < int8_t > ( number ) );
		case ir_type::I16: return static_cast < int64_t > ( static_cast < int16_t > ( number ) );
		case ir_type::I32: return static_cast < int64_t > ( static_cast < int32_t > ( number ) );
		default: return number;

	}

}

int64_t code::optimize_high ( bool is_signed, int64_t left, int64_t right ) {

	uint64_t a = static_cast < uint64_t > ( left );
	uint64_t b = static_cast < uint64_t > ( right );
	uint64_t a_low = a & 0xFFFFFFFFull;
	uint64_t b_low = b & 0xFFFFFFFFull;
	uint64_t middle = ( a >> 32 ) * b_low + ( ( a_low * b_low ) >> 32 );
	uint64_t other = a_low * ( b >> 32 ) + ( middle & 0xFFFFFFFFull );
	uint64_t high = ( a >> 32 ) * ( b >> 32 ) + ( middle >> 32 ) + ( other >> 32 );

	if ( is_signed && left < 0 )
		high -= b;

	if ( is_signed && right < 0 )
		high -= a;

	return static_cast < int64_t > ( high );

}

bool code::optimize_count ( ir_op op, ir_type type, int64_t given, int64_t& result ) {

	int32_t width = ir_size ( type ) * 8;
	uint64_t value = width == 64 ? static_cast < uint64_t > ( given ) : static_cast < uint32_t > ( given );
	uint64_t made = 0;

	if ( op == ir_op::COUNT_LEADING || op == ir_op::COUNT_TRAILING ) {

		if ( value == 0 )
			return false;

		result = 0;

		while ( ( ( value >> ( op == ir_op::COUNT_LEADING ? width - 1 - result : result ) ) & 1 ) == 0 )
			result++;

		return true;

	}

	for ( int32_t i = 0; i < width; i++ ) {

		uint64_t bit = ( value >> i ) & 1;

		if ( op == ir_op::COUNT_ONES )
			made += bit;
		else
			made |= bit << ( op == ir_op::REVERSE_BYTES ? width - 8 - ( i & ~7 ) + ( i & 7 ) : width - 1 - i );

	}

	result = optimize_wrap ( type, static_cast < int64_t > ( made ) );

	return true;

}

double code::optimize_real ( ir_type type, int64_t bits ) {

	if ( type == ir_type::F32 ) {

		float value = 0.0f;
		uint32_t low = static_cast < uint32_t > ( bits );

		stock::bytes_copy ( &value, &low, 4 );

		return static_cast < double > ( value );

	}

	double value = 0.0;

	stock::bytes_copy ( &value, &bits, 8 );

	return value;

}

int64_t code::optimize_bits ( ir_type type, double value ) {

	if ( type == ir_type::F32 ) {

		float single = static_cast < float > ( value );
		uint32_t bits = 0;

		stock::bytes_copy ( &bits, &single, 4 );

		return static_cast < int64_t > ( bits );

	}

	int64_t bits = 0;

	stock::bytes_copy ( &bits, &value, 8 );

	return bits;

}

bool code::optimize_constant ( const ir_function& from, int32_t value, int64_t& number ) {

	if ( value < 0 || from.values [ value ].op != ir_op::CONSTANT )
		return false;

	number = from.values [ value ].number;

	return true;

}

int32_t code::optimize_make_constant ( ir_function& into, ir_type type, int64_t number ) {

	ir_instruction made;

	made.op = ir_op::CONSTANT;
	made.type = type;
	made.number = ir_is_float ( type ) ? number : optimize_wrap ( type, number );
	into.values.push ( made );

	return into.values.count ( ) - 1;

}

int32_t code::optimize_truth ( const ir_function& from, const ir_instruction& one ) {

	int64_t number = 0;

	if ( ( one.op != ir_op::EQ && one.op != ir_op::NE ) || !optimize_constant ( from, one.b, number ) || number != 0 )
		return -1;

	int32_t asked = from.values [ one.a ].op == ir_op::EXTEND_U ? from.values [ one.a ].a : one.a;

	return from.values [ asked ].type == ir_type::B ? asked : -1;

}

bool code::optimize_narrow ( ir_function& into, int32_t value ) {

	const ir_instruction one = into.values [ value ];
	const ir_instruction left = into.values [ one.a ];
	const ir_instruction right = into.values [ one.b ];
	int64_t number = 0;

	if ( ( one.op != ir_op::EQ && one.op != ir_op::NE ) || ( left.op != ir_op::EXTEND_S && left.op != ir_op::EXTEND_U ) )
		return false;

	ir_type narrow = into.values [ left.a ].type;
	int32_t other = -1;

	if ( narrow != ir_type::I8 && narrow != ir_type::I16 )
		return false;

	if ( right.op == left.op && into.values [ right.a ].type == narrow ) {

		other = right.a;

	} else if ( optimize_constant ( into, one.b, number ) ) {

		int64_t kept = optimize_wrap ( narrow, number );

		if ( left.op == ir_op::EXTEND_U )
			kept &= narrow == ir_type::I8 ? 0xFF : 0xFFFF;

		if ( kept != optimize_wrap ( left.type, number ) )
			return false;

		other = optimize_make_constant ( into, narrow, number );

	} else {

		return false;

	}

	into.values [ value ].a = left.a;
	into.values [ value ].b = other;

	return true;

}

bool code::optimize_fold_one ( ir_function& into, int32_t value, int32_t& replacement ) {

	const ir_instruction one = into.values [ value ];
	int64_t a = 0;
	int64_t b = 0;
	bool ka = optimize_constant ( into, one.a, a );
	bool kb = optimize_constant ( into, one.b, b );
	ir_type type = one.type;
	ir_type operand = one.a >= 0 ? into.values [ one.a ].type : ir_type::NONE;
	bool wide = type == ir_type::I64;

	replacement = -1;

	switch ( one.op ) {

		case ir_op::ADD:
		case ir_op::SUB:
		case ir_op::MUL:
		case ir_op::AND:
		case ir_op::OR:
		case ir_op::XOR:
		case ir_op::SHL:
		case ir_op::SHR_U:
		case ir_op::SHR_S:
		case ir_op::DIV_S:
		case ir_op::DIV_U:
		case ir_op::REM_S:
		case ir_op::REM_U: {

			if ( ka && kb ) {

				uint64_t ua = wide ? static_cast < uint64_t > ( a ) : static_cast < uint32_t > ( a );
				uint64_t ub = wide ? static_cast < uint64_t > ( b ) : static_cast < uint32_t > ( b );
				int64_t sa = wide ? a : static_cast < int32_t > ( a );
				int64_t sb = wide ? b : static_cast < int32_t > ( b );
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

					default:

						if ( ub == 0 || ( ( one.op == ir_op::DIV_S || one.op == ir_op::REM_S ) && sb == -1 ) )
							return false;

						if ( one.op == ir_op::DIV_U )
							result = static_cast < int64_t > ( ua / ub );
						else if ( one.op == ir_op::REM_U )
							result = static_cast < int64_t > ( ua % ub );
						else if ( one.op == ir_op::DIV_S )
							result = sa / sb;
						else
							result = sa % sb;

						break;

				}

				replacement = optimize_make_constant ( into, type, result );

				return true;

			}

			int64_t right = wide ? b : static_cast < int32_t > ( b );
			int64_t left = wide ? a : static_cast < int32_t > ( a );

			if ( kb && right == 0 && ( one.op == ir_op::ADD || one.op == ir_op::SUB || one.op == ir_op::OR || one.op == ir_op::XOR || one.op == ir_op::SHL || one.op == ir_op::SHR_U || one.op == ir_op::SHR_S ) ) {

				replacement = one.a;

				return true;

			}

			if ( ka && left == 0 && ( one.op == ir_op::ADD || one.op == ir_op::OR || one.op == ir_op::XOR ) ) {

				replacement = one.b;

				return true;

			}

			if ( ( kb && right == 1 && ( one.op == ir_op::MUL || one.op == ir_op::DIV_S || one.op == ir_op::DIV_U ) ) || ( kb && right == -1 && one.op == ir_op::AND ) ) {

				replacement = one.a;

				return true;

			}

			if ( ka && left == 1 && one.op == ir_op::MUL ) {

				replacement = one.b;

				return true;

			}

			if ( ( kb && right == 0 && ( one.op == ir_op::MUL || one.op == ir_op::AND ) ) || ( ka && left == 0 && ( one.op == ir_op::MUL || one.op == ir_op::AND ) ) ) {

				replacement = optimize_make_constant ( into, type, 0 );

				return true;

			}

			return false;

		}

		case ir_op::NEG:
		case ir_op::NOT:

			if ( !ka )
				return false;

			replacement = optimize_make_constant ( into, type, one.op == ir_op::NEG ? static_cast < int64_t > ( 0ull - static_cast < uint64_t > ( a ) ) : ~a );

			return true;

		case ir_op::EQ:
		case ir_op::NE:
		case ir_op::LT_S:
		case ir_op::LE_S:
		case ir_op::GT_S:
		case ir_op::GE_S:
		case ir_op::LT_U:
		case ir_op::LE_U:
		case ir_op::GT_U:
		case ir_op::GE_U: {

			int32_t truth_of = optimize_truth ( into, one );

			if ( truth_of >= 0 && one.op == ir_op::NE ) {

				replacement = truth_of;

				return true;

			}

			if ( truth_of >= 0 && into.stage != ir_stage::WRITTEN && ir_opposite ( into.values [ truth_of ].op ) != ir_op::NOP ) {

				into.values [ value ].op = ir_opposite ( into.values [ truth_of ].op );
				into.values [ value ].a = into.values [ truth_of ].a;
				into.values [ value ].b = into.values [ truth_of ].b;

				return true;

			}

			if ( !ka || !kb )
				return into.stage != ir_stage::WRITTEN && optimize_narrow ( into, value );

			bool full = operand == ir_type::I64;
			int64_t sa = full ? a : optimize_wrap ( operand, a );
			int64_t sb = full ? b : optimize_wrap ( operand, b );
			uint64_t ua = full ? static_cast < uint64_t > ( a ) : static_cast < uint64_t > ( sa ) & ( operand == ir_type::I32 ? 0xFFFFFFFFull : operand == ir_type::I16 ? 0xFFFFull : 0xFFull );
			uint64_t ub = full ? static_cast < uint64_t > ( b ) : static_cast < uint64_t > ( sb ) & ( operand == ir_type::I32 ? 0xFFFFFFFFull : operand == ir_type::I16 ? 0xFFFFull : 0xFFull );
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

			replacement = optimize_make_constant ( into, ir_type::B, truth ? 1 : 0 );

			return true;

		}

		case ir_op::FEQ:
		case ir_op::FNE:
		case ir_op::FLT:
		case ir_op::FLE:
		case ir_op::FGT:
		case ir_op::FGE: {

			if ( !ka || !kb )
				return false;

			double x = optimize_real ( operand, a );
			double y = optimize_real ( operand, b );
			bool truth = one.op == ir_op::FEQ ? x == y : one.op == ir_op::FNE ? x != y : one.op == ir_op::FLT ? x < y : one.op == ir_op::FLE ? x <= y : one.op == ir_op::FGT ? x > y : x >= y;

			replacement = optimize_make_constant ( into, ir_type::B, truth ? 1 : 0 );

			return true;

		}

		case ir_op::FADD:
		case ir_op::FSUB:
		case ir_op::FMUL:
		case ir_op::FDIV: {

			if ( !ka || !kb )
				return false;

			if ( type == ir_type::F32 ) {

				float x = static_cast < float > ( optimize_real ( type, a ) );
				float y = static_cast < float > ( optimize_real ( type, b ) );
				float r = one.op == ir_op::FADD ? x + y : one.op == ir_op::FSUB ? x - y : one.op == ir_op::FMUL ? x * y : x / y;

				replacement = optimize_make_constant ( into, type, optimize_bits ( type, static_cast < double > ( r ) ) );

				return true;

			}

			double x = optimize_real ( type, a );
			double y = optimize_real ( type, b );
			double r = one.op == ir_op::FADD ? x + y : one.op == ir_op::FSUB ? x - y : one.op == ir_op::FMUL ? x * y : x / y;

			replacement = optimize_make_constant ( into, type, optimize_bits ( type, r ) );

			return true;

		}

		case ir_op::FNEG:

			if ( !ka )
				return false;

			replacement = optimize_make_constant ( into, type, type == ir_type::F32 ? static_cast < int64_t > ( static_cast < uint32_t > ( a ) ^ 0x80000000u ) : static_cast < int64_t > ( static_cast < uint64_t > ( a ) ^ 0x8000000000000000ull ) );

			return true;

		case ir_op::EVALUATING:

			replacement = optimize_make_constant ( into, type, 0 );

			return true;

		case ir_op::FSQRT:

			if ( !ka )
				return false;

			replacement = optimize_make_constant ( into, type, type == ir_type::F32 ? optimize_bits ( type, static_cast < double > ( __builtin_sqrtf ( static_cast < float > ( optimize_real ( type, a ) ) ) ) ) : optimize_bits ( type, __builtin_sqrt ( optimize_real ( type, a ) ) ) );

			return true;

		case ir_op::MUL_HIGH_S:
		case ir_op::MUL_HIGH_U:

			if ( !ka || !kb )
				return false;

			replacement = optimize_make_constant ( into, type, optimize_high ( one.op == ir_op::MUL_HIGH_S, a, b ) );

			return true;

		case ir_op::COUNT_LEADING:
		case ir_op::COUNT_TRAILING:
		case ir_op::COUNT_ONES:
		case ir_op::REVERSE_BYTES:
		case ir_op::REVERSE_BITS: {

			int64_t counted = 0;

			if ( !ka || !optimize_count ( one.op, type, a, counted ) )
				return false;

			replacement = optimize_make_constant ( into, type, counted );

			return true;

		}

		case ir_op::EXTEND_S:
		case ir_op::EXTEND_U:
		case ir_op::TRUNCATE: {

			if ( !ka )
				return false;

			int64_t source = optimize_wrap ( operand, a );

			if ( one.op == ir_op::EXTEND_U ) {

				uint64_t mask = operand == ir_type::I32 ? 0xFFFFFFFFull : operand == ir_type::I16 ? 0xFFFFull : operand == ir_type::I8 ? 0xFFull : 1ull;

				source = static_cast < int64_t > ( static_cast < uint64_t > ( source ) & mask );

			}

			replacement = optimize_make_constant ( into, type, source );

			return true;

		}

		case ir_op::INT_TO_FLOAT_S:
		case ir_op::INT_TO_FLOAT_U: {

			if ( !ka )
				return false;

			int64_t source = operand == ir_type::I64 ? a : optimize_wrap ( operand, a );
			double value = 0.0;

			if ( type == ir_type::F32 )
				value = one.op == ir_op::INT_TO_FLOAT_U && operand == ir_type::I64 ? static_cast < double > ( static_cast < float > ( static_cast < uint64_t > ( source ) ) ) : static_cast < double > ( static_cast < float > ( source ) );
			else
				value = one.op == ir_op::INT_TO_FLOAT_U && operand == ir_type::I64 ? static_cast < double > ( static_cast < uint64_t > ( source ) ) : static_cast < double > ( source );

			replacement = optimize_make_constant ( into, type, optimize_bits ( type, value ) );

			return true;

		}

		case ir_op::FLOAT_WIDEN:
		case ir_op::FLOAT_NARROW:

			if ( !ka )
				return false;

			replacement = optimize_make_constant ( into, type, optimize_bits ( type, optimize_real ( operand, a ) ) );

			return true;

		case ir_op::SELECT:

			if ( !ka )
				return false;

			replacement = a ? one.b : one.c;

			return true;

		case ir_op::PHI: {

			int32_t same = -1;

			for ( int32_t i = 0; i < one.count; i++ ) {

				int32_t incoming = into.operands [ one.first + i * 2 + 1 ];

				if ( incoming == value || incoming == same )
					continue;

				if ( same >= 0 )
					return false;

				same = incoming;

			}

			if ( same < 0 )
				return false;

			replacement = same;

			return true;

		}

		default:

			return false;

	}

}

bool code::optimize_fold ( ir_function& into ) {

	stock::list < int32_t > forward;
	bool changed = false;

	forward.fill ( into.values.count ( ), -1 );

	for ( ir_block& block : into.blocks ) {

		if ( !block.alive )
			continue;

		for ( int32_t at : block.code ) {

			stock::list < int32_t* > places;

			ssa_operands ( into, at, places );

			for ( int32_t* place : places )
				if ( *place >= 0 && *place < forward.count ( ) )
					*place = ssa_resolve ( forward, *place );

			int32_t replacement = -1;

			if ( !optimize_fold_one ( into, at, replacement ) || replacement < 0 || replacement == at )
				continue;

			while ( forward.count ( ) < into.values.count ( ) )
				forward.push ( -1 );

			forward [ at ] = replacement;
			changed = true;

		}

	}

	if ( !changed )
		return false;

	while ( forward.count ( ) < into.values.count ( ) )
		forward.push ( -1 );

	ssa_forward ( into, forward );

	stock::list < uint8_t > removed;

	removed.fill ( into.values.count ( ), 0 );

	for ( int32_t v = 0; v < forward.count ( ); v++ )
		if ( forward [ v ] >= 0 )
			removed [ v ] = 1;

	ssa_remove_marked ( into, removed );

	return true;

}

bool code::optimize_must_stay ( const ir_function& from, const ir_instruction& one ) {

	int64_t divisor = 0;

	if ( one.op == ir_op::DIV_S || one.op == ir_op::DIV_U || one.op == ir_op::REM_S || one.op == ir_op::REM_U )
		return !optimize_constant ( from, one.b, divisor ) || divisor == 0;

	return ir_has_effect ( one.op ) || ( one.op == ir_op::LOAD && ( one.flags & IR_VOLATILE ) );

}

bool code::optimize_dead ( ir_function& into ) {

	stock::list < uint8_t > removed;
	stock::list < int32_t > wanted;
	stock::list < int32_t* > operands;
	bool changed = false;

	removed.fill ( into.values.count ( ), 1 );

	for ( const ir_block& block : into.blocks )
		for ( int32_t at : block.code )
			if ( block.alive && optimize_must_stay ( into, into.values [ at ] ) )
				wanted.push ( at );

	while ( !wanted.empty ( ) ) {

		int32_t at = wanted.back ( );

		wanted.pop ( );

		if ( !removed [ at ] )
			continue;

		removed [ at ] = 0;
		ssa_operands ( into, at, operands );

		for ( int32_t* operand : operands )
			wanted.push ( *operand );

	}

	for ( const ir_block& block : into.blocks )
		for ( int32_t at : block.code )
			changed = changed || ( block.alive && removed [ at ] );

	if ( changed )
		ssa_remove_marked ( into, removed );

	return changed;

}

void code::optimize_known ( ir_function& into, int32_t block, int32_t target, int32_t condition, bool truth ) {

	for ( int32_t at : into.blocks [ target ].code ) {

		const ir_instruction phi = into.values [ at ];

		if ( phi.op != ir_op::PHI )
			continue;

		for ( int32_t i = 0; i < phi.count; i++ ) {

			if ( into.operands [ phi.first + i * 2 ] != block || into.operands [ phi.first + i * 2 + 1 ] != condition )
				continue;

			int32_t known = optimize_make_constant ( into, ir_type::B, truth ? 1 : 0 );

			into.operands [ phi.first + i * 2 + 1 ] = known;

		}

	}

}

bool code::optimize_shorten ( ir_function& into, int32_t block, const stock::list < int32_t >& uses ) {

	if ( into.blocks [ block ].code.count ( ) != 2 )
		return false;

	int32_t asked = into.blocks [ block ].code [ 0 ];
	const ir_instruction phi = into.values [ asked ];
	const ir_instruction last = into.values [ into.blocks [ block ].code [ 1 ] ];
	bool changed = false;

	if ( phi.op != ir_op::PHI || last.op != ir_op::BRANCH || last.a != asked || uses [ asked ] != 1 )
		return false;

	for ( int32_t i = 0; i < phi.count; i++ ) {

		int32_t before = into.operands [ phi.first + i * 2 ];
		int64_t truth = 0;

		if ( !optimize_constant ( into, into.operands [ phi.first + i * 2 + 1 ], truth ) || ir_invoke_pad ( into, before ) >= 0 )
			continue;

		ir_instruction& way = into.values [ into.blocks [ before ].code.back ( ) ];
		int32_t target = static_cast < int32_t > ( truth ? last.number : last.extra );
		bool jumps = way.op == ir_op::JUMP && way.number == block;
		bool branches = way.op == ir_op::BRANCH && ( way.number == block ) != ( way.extra == block ) && way.number != target && way.extra != target;

		if ( target == block || ( !jumps && !branches ) )
			continue;

		if ( way.number == block )
			way.number = target;
		else
			way.extra = target;

		for ( int32_t at : into.blocks [ target ].code ) {

			ir_instruction& joined = into.values [ at ];

			if ( joined.op != ir_op::PHI )
				continue;

			int32_t first = into.operands.count ( );

			for ( int32_t k = 0; k < joined.count; k++ ) {

				int32_t from = into.operands [ joined.first + k * 2 ];
				int32_t value = into.operands [ joined.first + k * 2 + 1 ];

				into.operands.push ( from );
				into.operands.push ( value );

				if ( from == block ) {

					into.operands.push ( before );
					into.operands.push ( value );

				}

			}

			joined.count = ( into.operands.count ( ) - first ) / 2;
			joined.first = first;

		}

		changed = true;

	}

	return changed;

}

bool code::optimize_ways ( ir_function& into ) {

	stock::list < int32_t > uses;
	bool changed = false;

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ ) {

		if ( !into.blocks [ b ].alive || into.blocks [ b ].code.empty ( ) )
			continue;

		ir_instruction& last = into.values [ into.blocks [ b ].code.back ( ) ];

		if ( last.op != ir_op::BRANCH || last.number == last.extra )
			continue;

		int32_t yes = static_cast < int32_t > ( last.number );
		int32_t no = static_cast < int32_t > ( last.extra );
		int32_t condition = last.a;
		int32_t truth = into.values [ condition ].op == ir_op::EQ ? optimize_truth ( into, into.values [ condition ] ) : -1;

		if ( truth >= 0 ) {

			last.a = truth;
			last.number = no;
			last.extra = yes;

		}

		optimize_known ( into, b, yes, condition, true );
		optimize_known ( into, b, no, condition, false );

	}

	ssa_uses ( into, uses );

	for ( int32_t b = 0; b < into.blocks.count ( ); b++ )
		changed = ( into.blocks [ b ].alive && optimize_shorten ( into, b, uses ) ) || changed;

	return changed;

}

bool code::optimize_branches ( ir_function& into ) {

	bool changed = into.stage != ir_stage::WRITTEN && optimize_ways ( into );

	for ( ir_block& block : into.blocks ) {

		if ( !block.alive || block.code.empty ( ) )
			continue;

		ir_instruction& last = into.values [ block.code.back ( ) ];
		int64_t condition = 0;

		if ( last.op == ir_op::BRANCH && ( optimize_constant ( into, last.a, condition ) || last.number == last.extra ) ) {

			int64_t target = last.number == last.extra || condition != 0 ? last.number : last.extra;

			last.op = ir_op::JUMP;
			last.number = target;
			last.a = -1;
			changed = true;

		}

	}

	if ( changed ) {

		ssa_prune ( into );

		stock::list < stock::list < int32_t > > predecessors;

		ir_predecessors ( into, predecessors );

		for ( int32_t b = 0; b < into.blocks.count ( ); b++ ) {

			if ( !into.blocks [ b ].alive )
				continue;

			for ( int32_t at : into.blocks [ b ].code ) {

				ir_instruction& one = into.values [ at ];

				if ( one.op != ir_op::PHI )
					continue;

				int32_t kept = 0;

				for ( int32_t i = 0; i < one.count; i++ ) {

					int32_t from = into.operands [ one.first + i * 2 ];

					if ( !predecessors [ b ].has ( from ) )
						continue;

					into.operands [ one.first + kept * 2 ] = from;
					into.operands [ one.first + kept * 2 + 1 ] = into.operands [ one.first + i * 2 + 1 ];
					kept++;

				}

				one.count = kept;

			}

		}

	}

	return changed;

}

void code::optimize_function ( ir_function& into ) {

	for ( int32_t round = 0; round < OPTIMIZE_MOST_ROUNDS; round++ ) {

		bool changed = optimize_fold ( into );

		changed = optimize_branches ( into ) || changed;
		changed = optimize_dead ( into ) || changed;

		if ( !changed )
			break;

	}

}