#include "code/compile/middle/long_split/long_split.h"
#include "code/compile/back/machine/machine.h"
#include "code/compile/middle/ssa/ssa.h"
#include "code/compile/middle/wide/wide.h"
#include "stock/memory/bytes/bytes.h"

void code::long_split ( ir_module& module, int32_t function_index ) {

	wide_split ( module, function_index );

	if ( !module.functions [ function_index ].longs )
		return;

	long_state s;

	s.module = &module;
	s.into = &module.functions [ function_index ];

	ir_function& into = *s.into;
	int32_t current = into.current;
	ssa_graph graph;

	into.longs = false;
	ssa_prune ( into );
	ssa_build_graph ( into, graph );
	s.homes.resize ( into.values.count ( ) );

	for ( ir_instruction& one : into.values ) {

		s.types.push ( one.type );

		if ( one.op == ir_op::PARAMETER && ir_is_long_real ( one.type ) )
			one.type = ir_type::V128;

	}

	for ( ir_type& type : into.parameters )
		if ( ir_is_long_real ( type ) )
			type = ir_type::V128;

	for ( int32_t block : graph.order ) {

		stock::list < int32_t > code = stock::move ( into.blocks [ block ].code );

		into.blocks [ block ].code.clear ( );
		into.current = block;

		for ( int32_t i = 0; i < code.count ( ); i++ ) {

			bool jumps = i + 1 < code.count ( ) && into.values [ code [ i + 1 ] ].op == ir_op::JUMP;

			s.after = jumps ? static_cast < int32_t > ( into.values [ code [ i + 1 ] ].number ) : -1;
			into.place = into.values [ code [ i ] ].place;
			long_split_instruction ( s, code [ i ] );

		}

	}

	for ( int32_t phi : s.phis ) {

		for ( int32_t i = 0; i < into.values [ phi ].count; i++ ) {

			int32_t at = into.values [ phi ].first + i * 2 + 1;

			if ( into.values [ into.operands [ at ] ].op != ir_op::CONSTANT )
				continue;

			ir_instruction load;

			load.op = ir_op::LOAD;
			load.type = ir_type::V128;
			load.a = long_split_constant ( s, into.operands [ at ] );
			load.block = into.entry;
			into.operands [ at ] = into.values.count ( );
			into.values.push ( load );
			into.blocks [ into.entry ].code.insert ( 0, into.values.count ( ) - 1 );

		}

	}

	into.result = into.result == ir_type::F128 ? ir_type::V128 : into.result == ir_type::F80 ? ir_type::NONE : into.result;
	into.returning = static_cast < uint16_t > ( into.returning & ~IR_LONG_PAIR );
	into.current = current;

}

code::ir_type code::long_split_type ( const long_state& s, int32_t value ) {

	return value < 0 ? ir_type::NONE : value < s.types.count ( ) ? s.types [ value ] : s.into->values [ value ].type;

}

int32_t code::long_split_data ( long_state& s, const char* name, const void* bytes, int32_t size ) {

	int32_t symbol = ir_symbol_find ( *s.module, name, stock::length ( name ) );

	if ( symbol < 0 ) {

		symbol = ir_symbol_add ( *s.module, name, stock::length ( name ), ir_symbol_kind::READ_ONLY );

		ir_symbol& made = s.module->symbols [ symbol ];

		made.defined = true;
		made.local = true;
		made.align = size;
		made.size = size;
		made.bytes.add ( static_cast < const uint8_t* > ( bytes ), size );

	}

	return ir_symbol_address ( *s.into, symbol );

}

int32_t code::long_split_constant ( long_state& s, int32_t value ) {

	const int64_t numbers [ 2 ] = { s.into->values [ value ].number, s.into->values [ value ].extra };
	stock::writer name;

	name.add ( "(real " ).hex ( static_cast < uint64_t > ( numbers [ 1 ] ), 16 ).letter ( ' ' ).hex ( static_cast < uint64_t > ( numbers [ 0 ] ), 16 ).letter ( ')' );

	return long_split_data ( s, name.get ( ), numbers, LONG_SPLIT_SIZE );

}

int32_t code::long_split_value ( long_state& s, int32_t value ) {

	if ( s.into->values [ value ].op != ir_op::CONSTANT || !ir_is_long_real ( long_split_type ( s, value ) ) )
		return value;

	return ir_load ( *s.into, ir_type::V128, long_split_constant ( s, value ) );

}

int32_t code::long_split_address ( long_state& s, int32_t value ) {

	if ( s.into->values [ value ].op == ir_op::CONSTANT )
		return long_split_constant ( s, value );

	long_home& home = s.homes [ value ];

	if ( home.slot >= 0 && ( home.block < 0 || home.block == s.into->current ) )
		return home.slot;

	home.slot = long_split_kept ( s, value );
	home.block = s.into->current;

	return home.slot;

}

int32_t code::long_split_kept ( long_state& s, int32_t value ) {

	int32_t slot = ir_slot ( *s.into, LONG_SPLIT_SIZE, LONG_SPLIT_SIZE );

	ir_store ( *s.into, slot, value );

	return slot;

}

void code::long_split_become ( long_state& s, int32_t value, ir_op op, ir_type type, int32_t a, int32_t b ) {

	ir_instruction& done = s.into->values [ value ];

	done.op = op;
	done.type = type;
	done.a = a;
	done.b = b;
	done.c = -1;
	done.flags = 0;
	done.block = s.into->current;
	s.into->blocks [ s.into->current ].code.push ( value );

}

void code::long_split_push ( long_listing& made, int32_t code, int32_t reg ) {

	made.listing.bytes.push ( static_cast < uint8_t > ( code ) );
	made.listing.bytes.push ( static_cast < uint8_t > ( ( code >> 8 ) + reg ) );

}

void code::long_split_bytes ( long_listing& made, const uint8_t* bytes, int32_t count ) {

	made.listing.bytes.add ( bytes, count );

}

void code::long_split_give ( long_listing& made, int32_t reg, int32_t value ) {

	made.listing.inputs.push ( reg );
	made.values.push ( value );

}

void code::long_split_finish ( long_state& s, long_listing& made ) {

	made.listing.clobbers |= 1ull << MACHINE_RAX | 1ull << MACHINE_RCX | 1ull << MACHINE_RDX;
	ir_list ( *s.into, stock::move ( made.listing ), made.values );

}

int32_t code::long_split_call ( long_state& s, const char* name, ir_type result, int32_t a, int32_t b ) {

	int32_t symbol = ir_symbol_find ( *s.module, name, stock::length ( name ) );
	const int32_t given [ 2 ] = { a, b };

	if ( symbol < 0 )
		symbol = ir_symbol_add ( *s.module, name, stock::length ( name ), ir_symbol_kind::FUNCTION );

	return ir_call ( *s.into, result, -1, symbol, given, a < 0 ? 0 : b < 0 ? 1 : 2 );

}

int32_t code::long_split_shift ( long_state& s, bool upper, int32_t condition ) {

	const uint32_t steps [ 2 ] = { 0, upper ? 0x5F800000u : 0x5F000000u };
	int32_t index = ir_add ( *s.into, ir_op::EXTEND_U, ir_type::I64, condition );
	int32_t step = ir_add ( *s.into, ir_op::MUL, ir_type::I64, index, ir_constant ( *s.into, ir_type::I64, 4 ) );

	return ir_add ( *s.into, ir_op::ADD, ir_type::I64, long_split_data ( s, upper ? "(0 and 2^64)" : "(0 and 2^63)", steps, 8 ), step );

}

void code::long_split_instruction ( long_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	bool made = ir_is_long_real ( one.type );
	bool given = ir_is_long_real ( long_split_type ( s, one.a ) );

	if ( one.op == ir_op::STORE && ir_is_long_real ( long_split_type ( s, one.b ) ) ) {

		int32_t held = long_split_value ( s, one.b );

		into.values [ value ].b = held;
		into.blocks [ into.current ].code.push ( value );

		return;

	}

	if ( one.op == ir_op::CALL ) {

		for ( int32_t i = 0; i < one.count; i++ ) {

			int32_t held = long_split_value ( s, into.operands [ one.first + i ] );

			into.operands [ one.first + i ] = held;

		}

		long_split_result ( s, value );

		return;

	}

	if ( one.op == ir_op::RETURN && ( given || ( one.flags & IR_LONG_PAIR ) ) )
		return long_split_return ( s, value );

	if ( !made && !given ) {

		into.blocks [ into.current ].code.push ( value );

		return;

	}

	switch ( one.op ) {

		case ir_op::LOAD:

			long_split_become ( s, value, ir_op::LOAD, ir_type::V128, one.a, -1 );
			into.values [ value ].flags = one.flags;

			return;

		case ir_op::COPY:

			long_split_become ( s, value, ir_op::COPY, ir_type::V128, long_split_value ( s, one.a ), -1 );

			return;

		case ir_op::PHI:

			into.values [ value ].type = ir_type::V128;
			into.blocks [ into.current ].code.push ( value );
			s.phis.push ( value );

			return;

		case ir_op::SELECT: {

			int32_t yes = long_split_value ( s, one.b );
			int32_t no = long_split_value ( s, one.c );

			long_split_become ( s, value, ir_op::SELECT, ir_type::V128, one.a, yes );
			into.values [ value ].c = no;

			return;

		}

		case ir_op::FADD:
		case ir_op::FSUB:
		case ir_op::FMUL:
		case ir_op::FDIV:
		case ir_op::FSQRT:

			return long_split_arithmetic ( s, value );

		case ir_op::FNEG:

			return long_split_opposite ( s, value );

		case ir_op::INT_TO_FLOAT_S:
		case ir_op::INT_TO_FLOAT_U:

			return long_split_from_integer ( s, value );

		case ir_op::FLOAT_TO_INT_S:
		case ir_op::FLOAT_TO_INT_U:

			return long_split_to_integer ( s, value );

		case ir_op::FLOAT_WIDEN:
		case ir_op::FLOAT_NARROW:

			return long_split_resize ( s, value );

		default:

			return long_split_compare ( s, value );

	}

}

void code::long_split_arithmetic ( long_state& s, int32_t value ) {

	const ir_instruction one = s.into->values [ value ];
	int32_t at = one.op == ir_op::FSQRT ? 4 : static_cast < int32_t > ( one.op ) - static_cast < int32_t > ( ir_op::FADD );

	if ( one.type == ir_type::F128 ) {

		const char* names [ 4 ] = { "__addtf3", "__subtf3", "__multf3", "__divtf3" };
		int32_t a = long_split_value ( s, one.a );
		int32_t b = long_split_value ( s, one.b );

		long_split_become ( s, value, ir_op::COPY, ir_type::V128, long_split_call ( s, names [ at ], ir_type::V128, a, b ), -1 );

		return;

	}

	const int32_t codes [ 5 ] = { 0xC1DE, 0xE9DE, 0xC9DE, 0xF9DE, LONG_SPLIT_ROOT };
	int32_t slot = ir_slot ( *s.into, LONG_SPLIT_SIZE, LONG_SPLIT_SIZE );
	long_listing made;

	long_split_give ( made, MACHINE_RCX, long_split_address ( s, one.a ) );
	long_split_push ( made, LONG_SPLIT_LOAD, MACHINE_RCX );

	if ( one.op != ir_op::FSQRT ) {

		long_split_give ( made, MACHINE_RDX, long_split_address ( s, one.b ) );
		long_split_push ( made, LONG_SPLIT_LOAD, MACHINE_RDX );

	}

	long_split_give ( made, MACHINE_RAX, slot );
	long_split_push ( made, codes [ at ], 0 );
	long_split_push ( made, LONG_SPLIT_STORE, MACHINE_RAX );
	long_split_finish ( s, made );
	long_split_become ( s, value, ir_op::LOAD, ir_type::V128, slot, -1 );
	s.homes [ value ].slot = slot;

}

void code::long_split_opposite ( long_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	int32_t slot = long_split_kept ( s, long_split_value ( s, one.a ) );
	int32_t top = ir_offset ( into, slot, one.type == ir_type::F80 ? 8 : 14 );

	ir_store ( into, top, ir_add ( into, ir_op::XOR, ir_type::I16, ir_load ( into, ir_type::I16, top ), ir_constant ( into, ir_type::I16, -32768 ) ) );
	long_split_become ( s, value, ir_op::LOAD, ir_type::V128, slot, -1 );
	s.homes [ value ].slot = slot;

}

void code::long_split_compare ( long_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	int32_t at = static_cast < int32_t > ( one.op ) - static_cast < int32_t > ( ir_op::FEQ );

	if ( long_split_type ( s, one.a ) == ir_type::F128 ) {

		const char* names [ 6 ] = { "__eqtf2", "__netf2", "__lttf2", "__letf2", "__gttf2", "__getf2" };
		const ir_op tests [ 6 ] = { ir_op::EQ, ir_op::NE, ir_op::LT_S, ir_op::LE_S, ir_op::GT_S, ir_op::GE_S };
		int32_t a = long_split_value ( s, one.a );
		int32_t b = long_split_value ( s, one.b );
		int32_t order = long_split_call ( s, names [ at ], ir_type::I32, a, b );

		long_split_become ( s, value, tests [ at ], ir_type::B, order, ir_constant ( into, ir_type::I32, 0 ) );

		return;

	}

	const uint8_t same [ 8 ] = { 0x0F, 0x94, 0xC0, 0x0F, 0x9B, 0xC1, 0x20, 0xC8 };
	const uint8_t other [ 8 ] = { 0x0F, 0x95, 0xC0, 0x0F, 0x9A, 0xC1, 0x08, 0xC8 };
	const uint8_t above [ 3 ] = { 0x0F, 0x97, 0xC0 };
	const uint8_t least [ 3 ] = { 0x0F, 0x93, 0xC0 };
	const uint8_t* tests [ 6 ] = { same, other, above, least, above, least };
	bool turned = one.op == ir_op::FGT || one.op == ir_op::FGE;
	int32_t slot = ir_slot ( into, 1, 1 );
	long_listing made;

	long_split_give ( made, MACHINE_RCX, long_split_address ( s, one.a ) );
	long_split_give ( made, MACHINE_RDX, long_split_address ( s, one.b ) );
	long_split_push ( made, LONG_SPLIT_LOAD, turned ? MACHINE_RDX : MACHINE_RCX );
	long_split_push ( made, LONG_SPLIT_LOAD, turned ? MACHINE_RCX : MACHINE_RDX );
	long_split_push ( made, LONG_SPLIT_ORDER, 0 );
	long_split_push ( made, LONG_SPLIT_DROP, 0 );
	long_split_bytes ( made, tests [ at ], at < 2 ? 8 : 3 );
	made.listing.outputs.push ( MACHINE_RAX );
	made.listing.stored.push ( ir_type::I8 );
	made.values.push ( slot );
	long_split_finish ( s, made );
	long_split_become ( s, value, ir_op::NE, ir_type::B, -1, ir_constant ( into, ir_type::I8, 0 ) );
	into.blocks [ into.current ].code.pop ( );

	int32_t truth = ir_load ( into, ir_type::I8, slot );

	into.values [ value ].a = truth;
	into.blocks [ into.current ].code.push ( value );

}

void code::long_split_from_integer ( long_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	bool is_signed = one.op == ir_op::INT_TO_FLOAT_S;
	bool narrow = into.values [ one.a ].type == ir_type::I32;

	if ( one.type == ir_type::F128 ) {

		const char* name = narrow ? is_signed ? "__floatsitf" : "__floatunsitf" : is_signed ? "__floatditf" : "__floatunditf";

		long_split_become ( s, value, ir_op::COPY, ir_type::V128, long_split_call ( s, name, ir_type::V128, one.a, -1 ), -1 );

		return;

	}

	int32_t given = narrow ? ir_add ( into, is_signed ? ir_op::EXTEND_S : ir_op::EXTEND_U, ir_type::I64, one.a ) : one.a;
	int32_t slot = long_split_kept ( s, given );
	long_listing made;

	long_split_give ( made, MACHINE_RCX, slot );
	long_split_push ( made, LONG_SPLIT_LOAD_LONG, MACHINE_RCX );

	if ( !narrow && !is_signed ) {

		int32_t negative = ir_add ( into, ir_op::LT_S, ir_type::B, given, ir_constant ( into, ir_type::I64, 0 ) );

		long_split_give ( made, MACHINE_RDX, long_split_shift ( s, true, negative ) );
		long_split_push ( made, LONG_SPLIT_ADD_SINGLE, MACHINE_RDX );

	}

	long_split_push ( made, LONG_SPLIT_STORE, MACHINE_RCX );
	long_split_finish ( s, made );
	long_split_become ( s, value, ir_op::LOAD, ir_type::V128, slot, -1 );
	s.homes [ value ].slot = slot;

}

void code::long_split_to_integer ( long_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	bool is_signed = one.op == ir_op::FLOAT_TO_INT_S;
	bool narrow = one.type == ir_type::I32;

	if ( long_split_type ( s, one.a ) == ir_type::F128 ) {

		const char* name = narrow ? is_signed ? "__fixtfsi" : "__fixunstfsi" : is_signed ? "__fixtfdi" : "__fixunstfdi";

		long_split_become ( s, value, ir_op::COPY, one.type, long_split_call ( s, name, one.type, long_split_value ( s, one.a ), -1 ), -1 );

		return;

	}

	const uint8_t toward_zero [ 24 ] = { 0xD9, 0x38, 0x0F, 0xB7, 0x10, 0x81, 0xCA, 0x00, 0x0C, 0x00, 0x00, 0x66, 0x89, 0x50, 0x02, 0xD9, 0x68, 0x02, 0xDF, 0x78, 0x08, 0xD9, 0x28, 0x90 };
	int32_t slot = ir_slot ( into, LONG_SPLIT_SIZE, LONG_SPLIT_SIZE );
	int32_t large = -1;
	long_listing made;

	long_split_give ( made, MACHINE_RCX, long_split_address ( s, one.a ) );
	long_split_give ( made, MACHINE_RAX, slot );
	long_split_push ( made, LONG_SPLIT_LOAD, MACHINE_RCX );

	if ( !narrow && !is_signed ) {

		large = ir_add ( into, ir_op::FGE, ir_type::B, one.a, ir_long_real ( into, ir_type::F80, LATHE_INT64_LEAST, 0x403E ) );
		into.longs = false;
		into.blocks [ into.current ].code.pop ( );
		long_split_compare ( s, large );
		long_split_give ( made, MACHINE_RDX, long_split_shift ( s, false, large ) );
		long_split_push ( made, LONG_SPLIT_SUBTRACT_SINGLE, MACHINE_RDX );

	}

	long_split_bytes ( made, toward_zero, 23 );
	long_split_finish ( s, made );

	int32_t whole = ir_load ( into, ir_type::I64, ir_offset ( into, slot, 8 ) );

	if ( narrow )
		return long_split_become ( s, value, ir_op::TRUNCATE, ir_type::I32, whole, -1 );

	if ( is_signed )
		return long_split_become ( s, value, ir_op::COPY, ir_type::I64, whole, -1 );

	int32_t top = ir_add ( into, ir_op::SHL, ir_type::I64, ir_add ( into, ir_op::EXTEND_U, ir_type::I64, large ), ir_constant ( into, ir_type::I64, 63 ) );

	long_split_become ( s, value, ir_op::XOR, ir_type::I64, whole, top );

}

void code::long_split_resize ( long_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	ir_type from = long_split_type ( s, one.a );

	if ( one.type == ir_type::F128 || from == ir_type::F128 ) {

		ir_type other = one.type == ir_type::F128 ? from : one.type;
		const char* wider = other == ir_type::F32 ? "__extendsftf2" : other == ir_type::F64 ? "__extenddftf2" : "__extendxftf2";
		const char* smaller = other == ir_type::F32 ? "__trunctfsf2" : other == ir_type::F64 ? "__trunctfdf2" : "__trunctfxf2";

		if ( from == ir_type::F80 ) {

			int32_t given = long_split_value ( s, one.a );

			ir_store ( into, ir_outgoing ( into, 0, LONG_SPLIT_SIZE ), given );
			long_split_become ( s, value, ir_op::COPY, ir_type::V128, long_split_call ( s, wider, ir_type::V128, -1, -1 ), -1 );

		} else if ( one.type == ir_type::F80 ) {

			int32_t slot = ir_slot ( into, LONG_SPLIT_SIZE, LONG_SPLIT_SIZE );

			long_split_call ( s, smaller, ir_type::NONE, long_split_value ( s, one.a ), -1 );
			long_split_take ( s, slot, false );
			long_split_become ( s, value, ir_op::LOAD, ir_type::V128, slot, -1 );
			s.homes [ value ].slot = slot;

		} else {

			ir_type result = one.type == ir_type::F128 ? ir_type::V128 : one.type;

			long_split_become ( s, value, ir_op::COPY, result, long_split_call ( s, one.type == ir_type::F128 ? wider : smaller, result, long_split_value ( s, one.a ), -1 ), -1 );

		}

		return;

	}

	bool grows = one.type == ir_type::F80;
	bool single = ( grows ? from : one.type ) == ir_type::F32;
	int32_t slot = grows ? long_split_kept ( s, one.a ) : ir_slot ( into, LONG_SPLIT_SIZE, LONG_SPLIT_SIZE );
	long_listing made;

	long_split_give ( made, MACHINE_RAX, slot );

	if ( grows ) {

		long_split_push ( made, single ? LONG_SPLIT_LOAD_SINGLE : LONG_SPLIT_LOAD_DOUBLE, MACHINE_RAX );
		long_split_push ( made, LONG_SPLIT_STORE, MACHINE_RAX );

	} else {

		long_split_give ( made, MACHINE_RCX, long_split_address ( s, one.a ) );
		long_split_push ( made, LONG_SPLIT_LOAD, MACHINE_RCX );
		long_split_push ( made, single ? LONG_SPLIT_STORE_SINGLE : LONG_SPLIT_STORE_DOUBLE, MACHINE_RAX );

	}

	long_split_finish ( s, made );
	long_split_become ( s, value, ir_op::LOAD, grows ? ir_type::V128 : one.type, slot, -1 );

	if ( grows )
		s.homes [ value ].slot = slot;

}

void code::long_split_take ( long_state& s, int32_t slot, bool pair ) {

	const uint8_t second [ 3 ] = { 0xDB, 0x78 + MACHINE_RCX, LONG_SPLIT_SIZE };
	long_listing made;

	long_split_give ( made, MACHINE_RCX, slot );
	long_split_push ( made, LONG_SPLIT_STORE, MACHINE_RCX );

	if ( pair )
		long_split_bytes ( made, second, 3 );

	long_split_finish ( s, made );

}

void code::long_split_result ( long_state& s, int32_t value ) {

	ir_function& into = *s.into;
	ir_instruction one = into.values [ value ];
	bool pair = ( one.flags & IR_LONG_PAIR ) != 0;
	int32_t block = into.current;

	if ( one.type != ir_type::F80 ) {

		into.values [ value ].type = one.type == ir_type::F128 ? ir_type::V128 : one.type;
		into.blocks [ block ].code.push ( value );

		return;

	}

	int32_t slot = pair ? one.c : ir_slot ( into, LONG_SPLIT_SIZE, LONG_SPLIT_SIZE );
	bool leaves = ( one.flags & IR_INVOKE ) != 0;
	stock::list < int32_t > rest;

	one.type = ir_type::NONE;
	one.c = -1;
	one.flags = static_cast < uint16_t > ( one.flags & ~IR_LONG_PAIR );
	into.blocks [ block ].code.push ( into.values.count ( ) );
	into.values.push ( one );

	if ( leaves ) {

		rest = stock::move ( into.blocks [ s.after ].code );
		into.blocks [ s.after ].code.clear ( );
		into.current = s.after;

	}

	long_split_take ( s, slot, pair );
	long_split_become ( s, value, ir_op::LOAD, ir_type::V128, slot, -1 );
	s.homes [ value ].slot = slot;

	if ( leaves )
		into.blocks [ s.after ].code.add ( rest.data ( ), rest.count ( ) );

	into.current = block;

}

void code::long_split_return ( long_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	bool pair = ( one.flags & IR_LONG_PAIR ) != 0;
	int32_t held = one.a;

	if ( !pair && long_split_type ( s, one.a ) == ir_type::F128 ) {

		held = long_split_value ( s, one.a );

	} else {

		const uint8_t second [ 3 ] = { 0xDB, 0x68 + MACHINE_RCX, LONG_SPLIT_SIZE };
		long_listing made;

		long_split_give ( made, MACHINE_RCX, pair ? one.a : long_split_address ( s, one.a ) );

		if ( pair )
			long_split_bytes ( made, second, 3 );

		long_split_push ( made, LONG_SPLIT_LOAD, MACHINE_RCX );
		long_split_finish ( s, made );
		held = -1;

	}

	into.values [ value ].a = held;
	into.values [ value ].flags = static_cast < uint16_t > ( one.flags & ~IR_LONG_PAIR );
	into.blocks [ into.current ].code.push ( value );

}