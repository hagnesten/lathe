#include "code/compile/middle/wide/wide.h"
#include "code/compile/middle/ssa/ssa.h"

void code::wide_split ( ir_module& module, int32_t function_index ) {

	if ( !module.functions [ function_index ].wide )
		return;

	wide_state s;
	bool divides = false;

	for ( const ir_instruction& one : module.functions [ function_index ].values )
		divides = divides || ( one.type == ir_type::I128 && one.op >= ir_op::DIV_S && one.op <= ir_op::REM_U );

	s.divide = divides ? wide_make_divide ( module ) : -1;
	s.into = &module.functions [ function_index ];

	ir_function& into = *s.into;
	int32_t current = into.current;
	ssa_graph graph;

	into.wide = false;
	ssa_prune ( into );
	ssa_build_graph ( into, graph );
	s.pairs.resize ( into.values.count ( ) );

	for ( int32_t block : graph.order ) {

		stock::list < int32_t > code = stock::move ( into.blocks [ block ].code );

		into.blocks [ block ].code.clear ( );
		into.current = block;

		for ( int32_t i = 0; i < code.count ( ); i++ ) {

			bool jumps = i + 1 < code.count ( ) && into.values [ code [ i + 1 ] ].op == ir_op::JUMP;

			s.after = jumps ? static_cast < int32_t > ( into.values [ code [ i + 1 ] ].number ) : -1;
			into.place = into.values [ code [ i ] ].place;
			wide_instruction ( s, code [ i ] );

		}

	}

	for ( int32_t phi : s.phis ) {

		for ( int32_t i = 0; i < into.values [ phi ].count; i++ ) {

			int32_t from = into.operands [ into.values [ phi ].first + i * 2 ];
			wide_pair given = wide_of ( s, into.operands [ into.values [ phi ].first + i * 2 + 1 ] );

			ir_phi_add ( into, s.pairs [ phi ].low, from, given.low );
			ir_phi_add ( into, s.pairs [ phi ].high, from, given.high );

		}

	}

	for ( int32_t call : s.calls )
		into.values [ call ].type = ir_type::NONE;

	into.current = current;

}

int32_t code::wide_make_divide ( ir_module& module ) {

	int32_t symbol = ir_symbol_find ( module, WIDE_DIVIDE, stock::length ( WIDE_DIVIDE ) );

	if ( symbol >= 0 )
		return symbol;

	symbol = ir_symbol_add ( module, WIDE_DIVIDE, stock::length ( WIDE_DIVIDE ), ir_symbol_kind::FUNCTION );
	module.symbols [ symbol ].defined = true;
	module.symbols [ symbol ].local = true;
	module.symbols [ symbol ].function = module.functions.count ( );

	ir_function& into = module.functions.emplace ( );

	into.symbol = symbol;
	into.parameters.fill ( 4, ir_type::I64 );
	into.entry = ir_block_add ( into );

	int32_t small = ir_block_add ( into );
	int32_t loop = ir_block_add ( into );
	int32_t done = ir_block_add ( into );
	int32_t given = ir_parameter ( into, 0 );
	int32_t by = ir_parameter ( into, 1 );
	int32_t quotient = ir_parameter ( into, 2 );
	int32_t remainder = ir_parameter ( into, 3 );
	int32_t none = ir_constant ( into, ir_type::I64, 0 );
	int32_t one = ir_constant ( into, ir_type::I64, 1 );
	int32_t last = ir_constant ( into, ir_type::I64, 127 );
	int32_t nothing = ir_constant ( into, ir_type::I128, 0 );

	ir_block_enter ( into, into.entry );

	int32_t top = ir_load ( into, ir_type::I128, given );
	int32_t bottom = ir_load ( into, ir_type::I128, by );
	int32_t top_high = ir_load ( into, ir_type::I64, ir_offset ( into, given, 8 ) );
	int32_t bottom_high = ir_load ( into, ir_type::I64, ir_offset ( into, by, 8 ) );
	int32_t highs = ir_add ( into, ir_op::OR, ir_type::I64, top_high, bottom_high );
	int32_t short_enough = ir_add ( into, ir_op::EXTEND_U, ir_type::I64, ir_add ( into, ir_op::EQ, ir_type::B, highs, none ) );
	int32_t by_zero = ir_add ( into, ir_op::EXTEND_U, ir_type::I64, ir_add ( into, ir_op::EQ, ir_type::B, bottom, nothing ) );

	ir_branch ( into, ir_add ( into, ir_op::NE, ir_type::B, ir_add ( into, ir_op::OR, ir_type::I64, short_enough, by_zero ), none ), small, loop );
	ir_block_enter ( into, small );

	int32_t top_low = ir_load ( into, ir_type::I64, given );
	int32_t bottom_low = ir_load ( into, ir_type::I64, by );

	ir_store ( into, quotient, ir_add ( into, ir_op::EXTEND_U, ir_type::I128, ir_add ( into, ir_op::DIV_U, ir_type::I64, top_low, bottom_low ) ) );
	ir_store ( into, remainder, ir_add ( into, ir_op::EXTEND_U, ir_type::I128, ir_add ( into, ir_op::REM_U, ir_type::I64, top_low, bottom_low ) ) );
	ir_return ( into, -1 );
	ir_block_enter ( into, loop );

	int32_t digits = ir_phi ( into, ir_type::I128 );
	int32_t left = ir_phi ( into, ir_type::I128 );
	int32_t turns = ir_phi ( into, ir_type::I64 );
	int32_t carry = ir_add ( into, ir_op::TRUNCATE, ir_type::I64, ir_add ( into, ir_op::SHR_U, ir_type::I128, left, last ) );
	int32_t raised = ir_add ( into, ir_op::SHL, ir_type::I128, left, one );
	int32_t moved = ir_add ( into, ir_op::OR, ir_type::I128, raised, ir_add ( into, ir_op::SHR_U, ir_type::I128, digits, last ) );
	int32_t shifted = ir_add ( into, ir_op::SHL, ir_type::I128, digits, one );
	int32_t fits = ir_add ( into, ir_op::EXTEND_U, ir_type::I64, ir_add ( into, ir_op::GE_U, ir_type::B, moved, bottom ) );
	int32_t takes = ir_add ( into, ir_op::NE, ir_type::B, ir_add ( into, ir_op::OR, ir_type::I64, carry, fits ), none );
	int32_t next_left = ir_add ( into, ir_op::SELECT, ir_type::I128, takes, ir_add ( into, ir_op::SUB, ir_type::I128, moved, bottom ), moved );
	int32_t next_digits = ir_add ( into, ir_op::OR, ir_type::I128, shifted, ir_add ( into, ir_op::EXTEND_U, ir_type::I128, takes ) );
	int32_t next_turns = ir_add ( into, ir_op::SUB, ir_type::I64, turns, one );

	ir_branch ( into, ir_add ( into, ir_op::NE, ir_type::B, next_turns, none ), loop, done );
	ir_phi_add ( into, digits, into.entry, top );
	ir_phi_add ( into, digits, loop, next_digits );
	ir_phi_add ( into, left, into.entry, nothing );
	ir_phi_add ( into, left, loop, next_left );
	ir_phi_add ( into, turns, into.entry, ir_constant ( into, ir_type::I64, 128 ) );
	ir_phi_add ( into, turns, loop, next_turns );
	ir_block_enter ( into, done );
	ir_store ( into, quotient, next_digits );
	ir_store ( into, remainder, next_left );
	ir_return ( into, -1 );

	return symbol;

}

void code::wide_instruction ( wide_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	bool wide = one.type == ir_type::I128;
	bool from_wide = one.a >= 0 && into.values [ one.a ].type == ir_type::I128;

	if ( !wide && !from_wide && !( one.op == ir_op::STORE && into.values [ one.b ].type == ir_type::I128 ) ) {

		into.blocks [ into.current ].code.push ( value );

		return;

	}

	wide_pair made;

	switch ( one.op ) {

		case ir_op::LOAD:

			made = wide_load ( s, one.a );

			break;

		case ir_op::STORE:

			wide_store ( s, one.a, wide_of ( s, one.b ) );

			return;

		case ir_op::ADD:

			made = wide_plus ( s, wide_of ( s, one.a ), wide_of ( s, one.b ) );

			break;

		case ir_op::SUB:

			made = wide_minus ( s, wide_of ( s, one.a ), wide_of ( s, one.b ) );

			break;

		case ir_op::MUL:

			made = wide_times ( s, wide_of ( s, one.a ), wide_of ( s, one.b ) );

			break;

		case ir_op::DIV_S:
		case ir_op::DIV_U:
		case ir_op::REM_S:
		case ir_op::REM_U:

			made = wide_quotient ( s, one.op, wide_of ( s, one.a ), wide_of ( s, one.b ) );

			break;

		case ir_op::AND:
		case ir_op::OR:
		case ir_op::XOR:

			made = wide_each ( s, one.op, wide_of ( s, one.a ), wide_of ( s, one.b ) );

			break;

		case ir_op::SHL:
		case ir_op::SHR_U:
		case ir_op::SHR_S:

			made = wide_shift ( s, one.op, wide_of ( s, one.a ), one.b );

			break;

		case ir_op::NEG:

			made = wide_negate_if ( s, wide_of ( s, one.a ), wide_number ( s, -1 ) );

			break;

		case ir_op::NOT: {

			wide_pair given = wide_of ( s, one.a );

			made.low = ir_add ( into, ir_op::NOT, ir_type::I64, given.low );
			made.high = ir_add ( into, ir_op::NOT, ir_type::I64, given.high );

			break;

		}

		case ir_op::EXTEND_S:
		case ir_op::EXTEND_U:

			made.low = into.values [ one.a ].type == ir_type::I64 ? one.a : ir_add ( into, one.op, ir_type::I64, one.a );
			made.high = one.op == ir_op::EXTEND_S ? wide_add ( s, ir_op::SHR_S, made.low, wide_number ( s, 63 ) ) : wide_number ( s, 0 );

			break;

		case ir_op::TRUNCATE:

			into.values [ value ].a = wide_of ( s, one.a ).low;
			into.values [ value ].op = one.type == ir_type::I64 ? ir_op::COPY : ir_op::TRUNCATE;
			into.blocks [ into.current ].code.push ( value );

			return;

		case ir_op::INT_TO_FLOAT_S:
		case ir_op::INT_TO_FLOAT_U:

			wide_to_float ( s, value );

			return;

		case ir_op::FLOAT_TO_INT_S:
		case ir_op::FLOAT_TO_INT_U:

			made = wide_from_float ( s, one );

			break;

		case ir_op::PHI:

			made.low = ir_phi ( into, ir_type::I64 );
			made.high = ir_phi ( into, ir_type::I64 );
			s.phis.push ( value );

			break;

		case ir_op::SELECT:

			made = wide_choose ( s, one.a, wide_of ( s, one.b ), wide_of ( s, one.c ) );

			break;

		case ir_op::COPY:

			made = wide_of ( s, one.a );

			break;

		case ir_op::CALL:

			wide_call ( s, value );

			return;

		case ir_op::RETURN: {

			int32_t slot = ir_slot ( into, 16, 16 );

			wide_store ( s, slot, wide_of ( s, one.a ) );
			into.values [ value ].a = slot;
			into.values [ value ].flags |= IR_WIDE;
			into.returning |= IR_WIDE;
			into.blocks [ into.current ].code.push ( value );

			return;

		}

		default:

			wide_compare ( s, value );

			return;

	}

	s.pairs [ value ] = made;

}

code::wide_pair code::wide_of ( wide_state& s, int32_t value ) {

	const ir_instruction one = s.into->values [ value ];

	if ( one.op != ir_op::CONSTANT )
		return s.pairs [ value ];

	wide_pair made;

	made.low = wide_number ( s, one.number );
	made.high = wide_number ( s, one.number < 0 ? -1 : 0 );

	return made;

}

int32_t code::wide_add ( wide_state& s, ir_op op, int32_t a, int32_t b ) {

	return ir_add ( *s.into, op, ir_type::I64, a, b );

}

int32_t code::wide_test ( wide_state& s, ir_op op, int32_t a, int32_t b ) {

	return ir_add ( *s.into, ir_op::EXTEND_U, ir_type::I64, ir_add ( *s.into, op, ir_type::B, a, b ) );

}

int32_t code::wide_number ( wide_state& s, int64_t number ) {

	return ir_constant ( *s.into, ir_type::I64, number );

}

code::wide_pair code::wide_load ( wide_state& s, int32_t address ) {

	wide_pair made;

	made.low = ir_load ( *s.into, ir_type::I64, address );
	made.high = ir_load ( *s.into, ir_type::I64, ir_offset ( *s.into, address, 8 ) );

	return made;

}

void code::wide_store ( wide_state& s, int32_t address, const wide_pair& value ) {

	ir_store ( *s.into, address, value.low );
	ir_store ( *s.into, ir_offset ( *s.into, address, 8 ), value.high );

}

code::wide_pair code::wide_plus ( wide_state& s, const wide_pair& a, const wide_pair& b ) {

	wide_pair made;

	made.low = wide_add ( s, ir_op::ADD, a.low, b.low );

	int32_t highs = wide_add ( s, ir_op::ADD, a.high, b.high );

	made.high = wide_add ( s, ir_op::ADD, highs, wide_test ( s, ir_op::LT_U, made.low, a.low ) );

	return made;

}

code::wide_pair code::wide_minus ( wide_state& s, const wide_pair& a, const wide_pair& b ) {

	wide_pair made;

	made.low = wide_add ( s, ir_op::SUB, a.low, b.low );

	int32_t highs = wide_add ( s, ir_op::SUB, a.high, b.high );

	made.high = wide_add ( s, ir_op::SUB, highs, wide_test ( s, ir_op::LT_U, a.low, b.low ) );

	return made;

}

code::wide_pair code::wide_times ( wide_state& s, const wide_pair& a, const wide_pair& b ) {

	wide_pair made;
	int32_t rising = wide_add ( s, ir_op::MUL, a.low, b.high );
	int32_t crossed = wide_add ( s, ir_op::ADD, rising, wide_add ( s, ir_op::MUL, a.high, b.low ) );

	made.low = wide_add ( s, ir_op::MUL, a.low, b.low );
	made.high = wide_add ( s, ir_op::ADD, wide_add ( s, ir_op::MUL_HIGH_U, a.low, b.low ), crossed );

	return made;

}

code::wide_pair code::wide_each ( wide_state& s, ir_op op, const wide_pair& a, const wide_pair& b ) {

	wide_pair made;

	made.low = wide_add ( s, op, a.low, b.low );
	made.high = wide_add ( s, op, a.high, b.high );

	return made;

}

code::wide_pair code::wide_choose ( wide_state& s, int32_t condition, const wide_pair& yes, const wide_pair& no ) {

	wide_pair made;

	made.low = ir_add ( *s.into, ir_op::SELECT, ir_type::I64, condition, yes.low, no.low );
	made.high = ir_add ( *s.into, ir_op::SELECT, ir_type::I64, condition, yes.high, no.high );

	return made;

}

code::wide_pair code::wide_negate_if ( wide_state& s, const wide_pair& a, int32_t mask ) {

	wide_pair both;

	both.low = mask;
	both.high = mask;

	return wide_minus ( s, wide_each ( s, ir_op::XOR, a, both ), both );

}

code::wide_pair code::wide_shift ( wide_state& s, ir_op op, const wide_pair& a, int32_t count ) {

	ir_function& into = *s.into;
	int32_t by = into.values [ count ].type == ir_type::I64 ? count : into.values [ count ].type == ir_type::I128 ? wide_of ( s, count ).low : ir_add ( into, ir_op::EXTEND_U, ir_type::I64, count );
	bool left = op == ir_op::SHL;
	int32_t fill = op == ir_op::SHR_S ? wide_add ( s, ir_op::SHR_S, a.high, wide_number ( s, 63 ) ) : wide_number ( s, 0 );
	int32_t near = left ? a.low : a.high;
	int32_t far = left ? a.high : a.low;
	int32_t halved = wide_add ( s, left ? ir_op::SHR_U : ir_op::SHL, near, wide_number ( s, 1 ) );
	int32_t crossing = wide_add ( s, left ? ir_op::SHR_U : ir_op::SHL, halved, wide_add ( s, ir_op::XOR, by, wide_number ( s, 63 ) ) );
	int32_t moved = wide_add ( s, op, near, by );
	int32_t joined = wide_add ( s, ir_op::OR, wide_add ( s, left ? ir_op::SHL : ir_op::SHR_U, far, by ), crossing );
	int32_t whole = ir_add ( into, ir_op::NE, ir_type::B, wide_add ( s, ir_op::AND, by, wide_number ( s, 64 ) ), wide_number ( s, 0 ) );
	int32_t new_near = ir_add ( into, ir_op::SELECT, ir_type::I64, whole, fill, moved );
	int32_t new_far = ir_add ( into, ir_op::SELECT, ir_type::I64, whole, moved, joined );
	wide_pair made;

	made.low = left ? new_near : new_far;
	made.high = left ? new_far : new_near;

	return made;

}

code::wide_pair code::wide_quotient ( wide_state& s, ir_op op, const wide_pair& a, const wide_pair& b ) {

	bool is_signed = op == ir_op::DIV_S || op == ir_op::REM_S;
	bool remainder = op == ir_op::REM_S || op == ir_op::REM_U;
	int32_t places [ 4 ];

	for ( int32_t i = 0; i < 4; i++ )
		places [ i ] = ir_slot ( *s.into, 16, 16 );

	int32_t a_sign = is_signed ? wide_add ( s, ir_op::SHR_S, a.high, wide_number ( s, 63 ) ) : -1;
	int32_t b_sign = is_signed ? wide_add ( s, ir_op::SHR_S, b.high, wide_number ( s, 63 ) ) : -1;

	wide_store ( s, places [ 0 ], is_signed ? wide_negate_if ( s, a, a_sign ) : a );
	wide_store ( s, places [ 1 ], is_signed ? wide_negate_if ( s, b, b_sign ) : b );
	ir_call ( *s.into, ir_type::NONE, -1, s.divide, places, 4 );

	wide_pair made = wide_load ( s, places [ remainder ? 3 : 2 ] );

	if ( !is_signed )
		return made;

	return wide_negate_if ( s, made, remainder ? a_sign : wide_add ( s, ir_op::XOR, a_sign, b_sign ) );

}

int32_t code::wide_less ( wide_state& s, bool is_signed, const wide_pair& a, const wide_pair& b ) {

	int32_t equal = wide_test ( s, ir_op::EQ, a.high, b.high );
	int32_t tied = wide_add ( s, ir_op::AND, equal, wide_test ( s, ir_op::LT_U, a.low, b.low ) );

	return wide_add ( s, ir_op::OR, wide_test ( s, is_signed ? ir_op::LT_S : ir_op::LT_U, a.high, b.high ), tied );

}

void code::wide_compare ( wide_state& s, int32_t value ) {

	ir_op op = s.into->values [ value ].op;
	wide_pair a = wide_of ( s, s.into->values [ value ].a );
	wide_pair b = wide_of ( s, s.into->values [ value ].b );
	bool is_signed = op >= ir_op::LT_S && op <= ir_op::GE_S;
	bool swapped = op == ir_op::GT_S || op == ir_op::GT_U || op == ir_op::LE_S || op == ir_op::LE_U;
	bool opposite = op == ir_op::EQ || op == ir_op::LE_S || op == ir_op::LE_U || op == ir_op::GE_S || op == ir_op::GE_U;
	int32_t found = -1;

	if ( op == ir_op::EQ || op == ir_op::NE ) {

		wide_pair apart = wide_each ( s, ir_op::XOR, a, b );

		found = wide_add ( s, ir_op::OR, apart.low, apart.high );

	} else {

		found = swapped ? wide_less ( s, is_signed, b, a ) : wide_less ( s, is_signed, a, b );

	}

	ir_instruction& done = s.into->values [ value ];

	done.op = opposite ? ir_op::EQ : ir_op::NE;
	done.a = found;
	s.into->blocks [ s.into->current ].code.push ( value );
	s.into->values [ value ].b = wide_number ( s, 0 );

}

void code::wide_to_float ( wide_state& s, int32_t value ) {

	ir_function& into = *s.into;
	const ir_instruction one = into.values [ value ];
	bool is_double = one.type == ir_type::F64;
	bool is_signed = one.op == ir_op::INT_TO_FLOAT_S;
	wide_pair given = wide_of ( s, one.a );
	int32_t sign = is_signed ? wide_add ( s, ir_op::SHR_S, given.high, wide_number ( s, 63 ) ) : wide_number ( s, 0 );
	wide_pair size = wide_negate_if ( s, given, sign );
	int32_t none = wide_number ( s, 0 );

	if ( ir_is_long_real ( one.type ) ) {

		int32_t high = ir_add ( into, one.op, one.type, given.high );
		int32_t scaled = ir_add ( into, ir_op::FMUL, one.type, high, wide_power ( into, one.type, 64 ) );
		ir_instruction& joined = into.values [ value ];

		joined.op = ir_op::FADD;
		joined.a = scaled;
		into.values [ value ].b = ir_add ( into, ir_op::INT_TO_FLOAT_U, one.type, given.low );
		into.blocks [ into.current ].code.push ( value );

		return;

	}

	int32_t shift = wide_add ( s, ir_op::AND, ir_add ( into, ir_op::COUNT_LEADING, ir_type::I64, wide_add ( s, ir_op::OR, size.high, wide_number ( s, 1 ) ) ), wide_number ( s, 63 ) );
	wide_pair raised = wide_shift ( s, ir_op::SHL, size, shift );
	int32_t top = wide_add ( s, ir_op::OR, raised.high, wide_test ( s, ir_op::NE, raised.low, none ) );
	int32_t power = wide_add ( s, ir_op::SHL, wide_add ( s, ir_op::SUB, wide_number ( s, ( is_double ? 1023 : 127 ) + 64 ), shift ), wide_number ( s, is_double ? 52 : 23 ) );
	int32_t scale = ir_add ( into, ir_op::BITS, one.type, is_double ? power : ir_add ( into, ir_op::TRUNCATE, ir_type::I32, power ) );
	int32_t large = ir_add ( into, ir_op::FMUL, one.type, ir_add ( into, ir_op::INT_TO_FLOAT_U, one.type, top ), scale );
	int32_t small = ir_add ( into, ir_op::INT_TO_FLOAT_U, one.type, size.low );
	int32_t made = ir_add ( into, ir_op::SELECT, one.type, ir_add ( into, ir_op::EQ, ir_type::B, size.high, none ), small, large );
	int32_t opposite = ir_add ( into, ir_op::FNEG, one.type, made );
	ir_instruction& done = into.values [ value ];

	done.op = ir_op::SELECT;
	done.b = opposite;
	done.c = made;
	into.values [ value ].a = ir_add ( into, ir_op::NE, ir_type::B, sign, none );
	into.blocks [ into.current ].code.push ( value );

}

int32_t code::wide_power ( ir_function& into, ir_type type, int32_t exponent ) {

	if ( type == ir_type::F64 )
		return ir_constant ( into, type, static_cast < int64_t > ( 1023 + exponent ) << 52 );

	int64_t top = 16383 + exponent;

	return type == ir_type::F80 ? ir_long_real ( into, type, LATHE_INT64_LEAST, top ) : ir_long_real ( into, type, 0, top << 48 );

}

code::wide_pair code::wide_from_float ( wide_state& s, const ir_instruction& one ) {

	ir_function& into = *s.into;
	ir_type held = into.values [ one.a ].type;
	ir_type type = held == ir_type::F32 ? ir_type::F64 : held;
	int32_t given = type == held ? one.a : ir_add ( into, ir_op::FLOAT_WIDEN, type, one.a );
	int32_t negative = ir_add ( into, ir_op::FLT, ir_type::B, given, ir_constant ( into, type, 0 ) );
	int32_t size = ir_add ( into, ir_op::SELECT, type, negative, ir_add ( into, ir_op::FNEG, type, given ), given );
	wide_pair made;

	made.high = ir_add ( into, ir_op::FLOAT_TO_INT_U, ir_type::I64, ir_add ( into, ir_op::FMUL, type, size, wide_power ( into, type, -64 ) ) );

	int32_t above = ir_add ( into, ir_op::FMUL, type, ir_add ( into, ir_op::INT_TO_FLOAT_U, type, made.high ), wide_power ( into, type, 64 ) );

	made.low = ir_add ( into, ir_op::FLOAT_TO_INT_U, ir_type::I64, ir_add ( into, ir_op::FSUB, type, size, above ) );

	return wide_negate_if ( s, made, ir_add ( into, ir_op::NEG, ir_type::I64, ir_add ( into, ir_op::EXTEND_U, ir_type::I64, negative ) ) );

}

void code::wide_call ( wide_state& s, int32_t value ) {

	ir_function& into = *s.into;
	int32_t slot = ir_slot ( into, 16, 16 );
	ir_instruction& one = into.values [ value ];

	one.c = slot;
	one.flags |= IR_WIDE;
	s.calls.push ( value );
	into.blocks [ into.current ].code.push ( value );

	if ( ( one.flags & IR_INVOKE ) == 0 ) {

		s.pairs [ value ] = wide_load ( s, slot );

		return;

	}

	int32_t block = into.current;
	stock::list < int32_t > rest = stock::move ( into.blocks [ s.after ].code );

	into.blocks [ s.after ].code.clear ( );
	into.current = s.after;
	s.pairs [ value ] = wide_load ( s, slot );
	into.blocks [ s.after ].code.add ( rest.data ( ), rest.count ( ) );
	into.current = block;

}