#include "code/compile/back/arm64/arm_select/arm_select.h"
#include "code/compile/back/arm64/arm_dividing/arm_dividing.h"
#include "code/compile/back/arm64/arm_fields/arm_fields.h"
#include "code/compile/back/arm64/arm_known/arm_known.h"
#include "code/compile/back/arm64/arm_lanes/arm_lanes.h"
#include "stock/essentials/bits/bits.h"

code::machine_instruction& code::arm_select_form ( select_state& s, uint32_t word, int32_t made, int32_t left, int32_t right, int32_t third ) {

	machine_operand into = made >= 0 ? machine_register ( made, 8 ) : machine_operand ( );
	machine_operand given = machine_register ( left >= 0 ? left : -1, 8 );

	if ( made == ARM_SELECT_ZERO )
		word |= ARM_ENCODE_INTO_ZERO;

	if ( left == ARM_SELECT_ZERO )
		word |= ARM_ENCODE_FIRST_ZERO;

	if ( right == ARM_SELECT_ZERO )
		word |= ARM_ENCODE_SECOND_ZERO;

	if ( third == ARM_SELECT_ZERO )
		word |= ARM_ENCODE_THIRD_ZERO;

	given.index = right >= 0 ? right : -1;
	into.index = third >= 0 ? third : -1;

	machine_instruction& form = select_emit ( s, made >= 0 ? machine_op::ARM_FORM : machine_op::ARM_FORM_TAKES, 8, into, given );

	form.target = static_cast < int32_t > ( word );

	return form;

}

int32_t code::arm_select_made ( select_state& s, uint32_t word, int32_t left, int32_t right, int32_t third ) {

	int32_t made = machine_new_register ( *s.into, MACHINE_GENERAL );

	arm_select_form ( s, word, made, left, right, third );

	return made;

}

uint32_t code::arm_select_wide ( uint32_t word, uint8_t width ) {

	return width == 8 ? word | ARM_ENCODE_WIDE : word;

}

uint32_t code::arm_select_double ( uint32_t word, uint8_t size ) {

	return size == 8 ? word | ARM_ENCODE_DOUBLE : word;

}

uint32_t code::arm_select_bits ( bool is_signed, uint8_t width, int32_t first, int32_t last ) {

	uint32_t word = is_signed ? ARM_BITS_SIGNED : ARM_BITS_UNSIGNED;

	return ( width == 8 ? word | ARM_ENCODE_WIDE | ARM_BITS_NUMBER : word ) | static_cast < uint32_t > ( first ) << 16 | static_cast < uint32_t > ( last ) << 10;

}

int64_t code::arm_select_number_of ( const ir_instruction& one ) {

	switch ( one.type ) {

		case ir_type::I64: return one.number;
		case ir_type::I32: return static_cast < int32_t > ( one.number );
		case ir_type::I16: return static_cast < int16_t > ( one.number );
		case ir_type::B: return one.number & 1;
		default: return static_cast < int8_t > ( one.number );

	}

}

bool code::arm_select_number ( const select_state& s, int32_t value, int64_t& number ) {

	const ir_instruction& one = s.from->values [ value ];

	if ( one.op != ir_op::CONSTANT || select_float ( one.type ) )
		return false;

	number = arm_select_number_of ( one );

	return true;

}

int32_t code::arm_select_loaded ( select_state& s, uint64_t number, uint8_t width ) {

	int32_t made = machine_new_register ( *s.into, MACHINE_GENERAL );

	select_emit ( s, machine_op::ARM_NUMBER, width, machine_register ( made, width ), machine_immediate ( static_cast < int64_t > ( number ), width ) );

	return made;

}

int32_t code::arm_select_register ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];

	if ( one.op == ir_op::CONSTANT ) {

		if ( !select_float ( one.type ) ) {

			int64_t number = arm_select_number_of ( one );
			bool wide = one.type == ir_type::I64 && ( number >> 32 ) != 0;

			return arm_select_loaded ( s, wide ? static_cast < uint64_t > ( number ) : static_cast < uint32_t > ( number ), wide ? 8 : 4 );

		}

		int32_t made = machine_new_register ( *s.into, select_kind ( one.type ) );
		uint8_t size = one.type == ir_type::F32 ? 4 : 8;
		uint64_t bits = size == 4 ? static_cast < uint32_t > ( one.number ) : static_cast < uint64_t > ( one.number );

		select_emit ( s, machine_op::ARM_REAL, size, machine_register ( made, size ), machine_immediate ( static_cast < int64_t > ( bits ), size ) );

		return made;

	}

	if ( one.op == ir_op::SYMBOL || select_is_place ( one.op ) ) {

		int32_t made = machine_new_register ( *s.into, MACHINE_GENERAL );

		select_emit ( s, machine_op::ARM_ADDRESS, 8, machine_register ( made, 8 ), arm_select_memory ( s, value, 1 ) );

		return made;

	}

	return select_vreg ( s, value );

}

int32_t code::arm_select_given ( select_state& s, int32_t value ) {

	int64_t number = 0;

	return arm_select_number ( s, value, number ) && number == 0 ? ARM_SELECT_ZERO : arm_select_register ( s, value );

}

int32_t code::arm_select_extended ( select_state& s, int32_t value, bool is_signed ) {

	const ir_instruction& one = s.from->values [ value ];
	uint8_t size = select_size ( one.type );
	int64_t number = 0;

	if ( size >= 4 || one.type == ir_type::B )
		return arm_select_given ( s, value );

	if ( arm_select_number ( s, value, number ) ) {

		uint64_t bits = is_signed ? static_cast < uint32_t > ( number ) : static_cast < uint64_t > ( number ) & ( size == 1 ? 0xFFu : 0xFFFFu );

		return bits == 0 ? ARM_SELECT_ZERO : arm_select_loaded ( s, bits, 4 );

	}

	int32_t given = arm_select_register ( s, value );

	if ( !is_signed && one.op == ir_op::LOAD )
		return given;

	return arm_select_made ( s, arm_select_bits ( is_signed, 4, 0, size * 8 - 1 ), given );

}

void code::arm_select_copy ( select_state& s, int32_t made, int32_t from, uint8_t size ) {

	if ( from == ARM_SELECT_ZERO )
		select_emit ( s, machine_op::ARM_NUMBER, 4, machine_register ( made, 4 ), machine_immediate ( 0, 4 ) );
	else
		select_emit ( s, machine_op::COPY, size, machine_register ( made, size ), machine_register ( from, size ) );

}

void code::arm_select_jump ( select_state& s, int32_t to ) {

	select_emit ( s, machine_op::JMP, 8, machine_operand ( ), machine_operand ( ) ).target = to;

}

void code::arm_select_jump_if ( select_state& s, uint8_t condition, int32_t to ) {

	machine_instruction& jump = select_emit ( s, machine_op::JCC, 8, machine_operand ( ), machine_operand ( ) );

	jump.condition = condition;
	jump.target = to;

}

void code::arm_select_jump_on ( select_state& s, int32_t reg, uint8_t size, int32_t bit, uint8_t condition, int32_t to ) {

	machine_instruction& jump = select_emit ( s, machine_op::JCC, size, machine_register ( reg, size ), bit >= 0 ? machine_immediate ( bit, 1 ) : machine_operand ( ) );

	jump.condition = condition;
	jump.target = to;

}

code::machine_operand code::arm_select_memory ( select_state& s, int32_t address, uint8_t size ) {

	const ir_instruction& one = s.from->values [ address ];

	if ( one.op == ir_op::SLOT )
		return machine_slot_memory ( s.slot_of [ address ], 0, size );

	if ( one.op == ir_op::INCOMING ) {

		if ( one.number == IR_RETURN_PLACE )
			s.into->calls = true;

		return select_incoming ( one.number, size );

	}

	if ( one.op == ir_op::OUTGOING )
		return machine_memory ( one.extra == 0 && s.into->takes_stack ? ARM_X29 : ARM_SP, one.number, size );

	if ( one.op == ir_op::SYMBOL ) {

		machine_operand made = machine_symbol_memory ( static_cast < int32_t > ( one.number ), 0, size );
		const ir_symbol& named = s.module->symbols [ made.symbol ];

		if ( !named.defined && s.module->system == os::system_kind::LINUX ) {

			made.scale = ARM_ENCODE_SLOT;

			return made;

		}

		made.scale = named.defined && named.align < 16 ? static_cast < uint8_t > ( named.align > 0 ? named.align : 1 ) : named.defined ? 16 : 1;

		return made;

	}

	int64_t number = 0;

	if ( one.op != ir_op::ADD || one.type != ir_type::I64 )
		return machine_memory ( arm_select_register ( s, address ), 0, size );

	if ( arm_select_number ( s, one.b, number ) ) {

		const ir_instruction& left = s.from->values [ one.a ];

		if ( select_is_place ( left.op ) || left.op == ir_op::SYMBOL || ( s.folded [ one.a ] && s.from->values [ left.b ].op == ir_op::CONSTANT ) ) {

			machine_operand inner = arm_select_memory ( s, one.a, size );

			if ( machine_fits_32 ( number ) && machine_fits_32 ( inner.value + number ) ) {

				inner.value += number;

				return inner;

			}

		}

		if ( s.folded [ address ] || !s.module->optimize )
			return machine_memory ( arm_select_register ( s, one.a ), number, size );

	}

	if ( !s.folded [ address ] )
		return machine_memory ( select_vreg ( s, address ), 0, size );

	machine_operand made = machine_memory ( arm_select_register ( s, one.a ), 0, size );
	int32_t index = one.b;
	uint8_t scale = 1;

	if ( s.folded [ index ] && s.from->values [ index ].op != ir_op::EXTEND_S && s.from->values [ index ].op != ir_op::EXTEND_U ) {

		scale = size;
		index = s.from->values [ index ].a;

	}

	const ir_instruction& extend = s.from->values [ index ];

	if ( s.folded [ index ] ) {

		scale |= extend.op == ir_op::EXTEND_S ? ARM_ENCODE_SIGNED_INDEX : ARM_ENCODE_UNSIGNED_INDEX;
		index = extend.a;

	}

	made.scale = scale;
	made.index = arm_select_register ( s, index );

	return made;

}

code::machine_operand code::arm_select_moved ( select_state&, const machine_operand& from, int64_t offset, uint8_t size ) {

	machine_operand made = from;

	made.value += offset;
	made.size = size;

	return made;

}

uint8_t code::arm_select_condition ( ir_op op ) {

	switch ( op ) {

		case ir_op::EQ: return ARM_CC_EQ;
		case ir_op::NE: return ARM_CC_NE;
		case ir_op::LT_S: return ARM_CC_LT;
		case ir_op::LE_S: return ARM_CC_LE;
		case ir_op::GT_S: return ARM_CC_GT;
		case ir_op::GE_S: return ARM_CC_GE;
		case ir_op::LT_U: return ARM_CC_LO;
		case ir_op::LE_U: return ARM_CC_LS;
		case ir_op::GT_U: return ARM_CC_HI;
		case ir_op::GE_U: return ARM_CC_HS;
		case ir_op::FEQ: return ARM_CC_EQ;
		case ir_op::FNE: return ARM_CC_NE;
		case ir_op::FLT: return ARM_CC_MI;
		case ir_op::FLE: return ARM_CC_LS;
		case ir_op::FGT: return ARM_CC_GT;
		default: return ARM_CC_GE;

	}

}

uint8_t code::arm_select_flags ( select_state& s, const ir_instruction& one ) {

	const ir_instruction& first = s.from->values [ one.a ];
	uint8_t size = select_size ( first.type );
	uint8_t condition = arm_select_condition ( one.op );

	if ( select_float ( first.type ) ) {

		const ir_instruction& second = s.from->values [ one.b ];

		if ( second.op == ir_op::CONSTANT && second.number == 0 )
			arm_select_form ( s, arm_select_double ( ARM_FCOMPARE_ZERO, size ), -1, arm_select_register ( s, one.a ) );
		else
			arm_select_form ( s, arm_select_double ( ARM_FCOMPARE, size ), -1, arm_select_register ( s, one.a ), arm_select_register ( s, one.b ) );

		return condition;

	}

	int64_t number = 0;
	bool swapped = arm_select_number ( s, one.a, number ) && s.from->values [ one.b ].op != ir_op::CONSTANT;
	int32_t left = swapped ? one.b : one.a;
	int32_t right = swapped ? one.a : one.b;
	bool is_signed = one.op >= ir_op::LT_S && one.op <= ir_op::GE_S;
	uint8_t width = size == 8 ? 8 : 4;
	const ir_instruction& tested = s.from->values [ left ];

	if ( swapped ) {

		const uint8_t flipped [ 14 ] = { ARM_CC_EQ, ARM_CC_NE, ARM_CC_LS, ARM_CC_HI, 0, 0, 0, 0, ARM_CC_LO, ARM_CC_HS, ARM_CC_LE, ARM_CC_GT, ARM_CC_LT, ARM_CC_GE };

		condition = flipped [ condition ];

	}

	if ( arm_select_number ( s, right, number ) ) {

		uint32_t field = 0;

		if ( !is_signed && size < 4 )
			number &= size == 1 ? 0xFF : 0xFFFF;

		if ( s.folded [ left ] && tested.op == ir_op::AND ) {

			int64_t mask = 0;

			if ( arm_select_number ( s, tested.b, mask ) && arm_encode_logical ( static_cast < uint64_t > ( mask ), width, field ) )
				arm_select_form ( s, arm_select_wide ( ARM_ANDS_NUMBER, width ) | field << 10, ARM_SELECT_ZERO, arm_select_register ( s, tested.a ) );
			else
				arm_select_form ( s, arm_select_wide ( ARM_ANDS, width ), ARM_SELECT_ZERO, arm_select_given ( s, tested.a ), arm_select_given ( s, tested.b ) );

			return condition;

		}

		int32_t given = arm_select_extended ( s, left, is_signed );
		bool below = number < 0 && arm_encode_is_sum ( -number );

		if ( given >= 0 && ( below || arm_encode_is_sum ( number ) ) ) {

			uint64_t part = static_cast < uint64_t > ( below ? -number : number );
			uint32_t held = part < 4096 ? static_cast < uint32_t > ( part ) << 10 : 0x400000u | static_cast < uint32_t > ( part >> 12 ) << 10;

			arm_select_form ( s, arm_select_wide ( below ? ARM_ADDS_NUMBER : ARM_SUBS_NUMBER, width ) | held, ARM_SELECT_ZERO, given );

			return condition;

		}

		int32_t loaded = number == 0 ? ARM_SELECT_ZERO : arm_select_loaded ( s, width == 8 ? static_cast < uint64_t > ( number ) : static_cast < uint32_t > ( number ), width );

		arm_select_form ( s, arm_select_wide ( ARM_SUBS, width ), ARM_SELECT_ZERO, given, loaded );

		return condition;

	}

	int32_t given = arm_select_extended ( s, left, is_signed );

	arm_select_form ( s, arm_select_wide ( ARM_SUBS, width ), ARM_SELECT_ZERO, given, arm_select_extended ( s, right, is_signed ) );

	return condition;

}

uint8_t code::arm_select_flag_of ( select_state& s, int32_t value ) {

	if ( s.folded [ value ] )
		return arm_select_flags ( s, s.from->values [ value ] );

	arm_select_form ( s, ARM_SUBS_NUMBER, ARM_SELECT_ZERO, arm_select_register ( s, value ) );

	return ARM_CC_NE;

}

bool code::arm_select_test ( select_state& s, const ir_instruction& condition, int32_t yes, int32_t no ) {

	const ir_function& from = *s.from;
	const ir_instruction& left = from.values [ condition.a ];
	int64_t number = 0;
	int64_t mask = 0;
	uint8_t size = select_size ( left.type );

	if ( select_float ( left.type ) || !arm_select_number ( s, condition.b, number ) || number != 0 )
		return false;

	bool equal = condition.op == ir_op::EQ || condition.op == ir_op::LE_U;
	bool differs = condition.op == ir_op::NE || condition.op == ir_op::GT_U;

	if ( ( condition.op == ir_op::LT_S || condition.op == ir_op::GE_S ) && size >= 4 ) {

		int32_t given = arm_select_register ( s, condition.a );

		s.terminator [ condition.block ] = s.into->blocks [ s.current ].code.count ( );
		arm_select_jump_on ( s, given, size, size * 8 - 1, condition.op == ir_op::LT_S ? 1 : 0, yes );
		arm_select_jump ( s, no );

		return true;

	}

	if ( !equal && !differs )
		return false;

	bool bits = s.folded [ condition.a ] && left.op == ir_op::AND;

	if ( bits && !( arm_select_number ( s, left.b, mask ) && stock::bit_count ( static_cast < uint64_t > ( mask ) & ( size == 8 ? ~0ull : 0xFFFFFFFFull ) ) == 1 ) )
		return false;

	int32_t given = bits ? arm_select_register ( s, left.a ) : arm_select_extended ( s, condition.a, false );

	if ( given < 0 )
		return false;

	s.terminator [ condition.block ] = s.into->blocks [ s.current ].code.count ( );
	arm_select_jump_on ( s, given, size == 8 ? 8 : 4, bits ? stock::trailing_zeros ( static_cast < uint64_t > ( mask ) ) : -1, equal ? 0 : 1, yes );
	arm_select_jump ( s, no );

	return true;

}

void code::arm_select_branch ( select_state& s, const ir_instruction& one ) {

	int32_t yes = s.first_block [ static_cast < int32_t > ( one.number ) ];
	int32_t no = s.first_block [ static_cast < int32_t > ( one.extra ) ];
	const ir_instruction& condition = s.from->values [ one.a ];

	if ( condition.op == ir_op::CONSTANT ) {

		s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
		arm_select_jump ( s, condition.number ? yes : no );

		return;

	}

	if ( s.folded [ one.a ] ) {

		if ( arm_select_test ( s, condition, yes, no ) )
			return;

		uint8_t when = arm_select_flags ( s, condition );

		s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( ) - 1;
		arm_select_jump_if ( s, when, yes );
		arm_select_jump ( s, no );

		return;

	}

	int32_t flag = arm_select_register ( s, one.a );

	s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
	arm_select_jump_on ( s, flag, 4, 0, 1, yes );
	arm_select_jump ( s, no );

}

bool code::arm_select_is_shift ( const ir_function& from, const ir_instruction& one ) {

	return ( one.op == ir_op::SHL || one.op == ir_op::SHR_U || one.op == ir_op::SHR_S ) && select_size ( one.type ) >= 4 && from.values [ one.b ].op == ir_op::CONSTANT;

}

void code::arm_select_sum ( select_state& s, const ir_instruction& one, int32_t made ) {

	const ir_function& from = *s.from;
	uint8_t width = select_size ( one.type ) == 8 ? 8 : 4;
	int64_t number = 0;
	int32_t first = one.a;
	int32_t second = one.b;
	bool sums = one.op == ir_op::ADD || one.op == ir_op::SUB;

	if ( s.folded [ first ] && !s.rotation_of.empty ( ) && s.rotation_of [ first ] >= 0 )
		return arm_fields_rotate ( s, one, made );

	if ( from.values [ first ].op == ir_op::CONSTANT && one.op != ir_op::SUB )
		stock::swap ( first, second );

	if ( one.op == ir_op::ADD && width == 8 && ( select_is_place ( from.values [ first ].op ) || from.values [ first ].op == ir_op::SYMBOL ) && arm_select_number ( s, second, number ) && machine_fits_32 ( number ) ) {

		machine_operand place = arm_select_memory ( s, first, 1 );

		place.value += number;
		select_emit ( s, machine_op::ARM_ADDRESS, 8, machine_register ( made, 8 ), place );

		return;

	}

	if ( one.op == ir_op::AND && s.folded [ first ] && arm_select_number ( s, second, number ) ) {

		const ir_instruction& moved = from.values [ first ];
		int32_t shift = arm_fields_shift ( from, moved );

		arm_select_form ( s, arm_select_bits ( false, width, shift, shift + arm_fields_length ( static_cast < uint64_t > ( number ), width ) - 1 ), made, arm_select_register ( s, moved.a ) );

		return;

	}

	if ( arm_select_number ( s, second, number ) ) {

		int32_t left = arm_select_register ( s, first );
		uint32_t field = 0;

		if ( sums ) {

			int64_t amount = one.op == ir_op::SUB ? static_cast < int64_t > ( 0 - static_cast < uint64_t > ( number ) ) : number;

			if ( width == 4 )
				amount = static_cast < int32_t > ( amount );

			bool below = amount < 0;
			uint64_t part = below ? 0 - static_cast < uint64_t > ( amount ) : static_cast < uint64_t > ( amount );

			if ( part < 16777216 ) {

				uint32_t word = arm_select_wide ( below ? ARM_SUB_NUMBER : ARM_ADD_NUMBER, width );

				if ( arm_encode_is_sum ( static_cast < int64_t > ( part ) ) )
					arm_select_form ( s, part < 4096 ? word | static_cast < uint32_t > ( part ) << 10 : word | 0x400000u | static_cast < uint32_t > ( part >> 12 ) << 10, made, left );
				else
					arm_select_form ( s, word | static_cast < uint32_t > ( part & 4095 ) << 10, made, arm_select_made ( s, word | 0x400000u | static_cast < uint32_t > ( part >> 12 ) << 10, left ) );

				return;

			}

		} else if ( arm_encode_logical ( static_cast < uint64_t > ( number ), width, field ) ) {

			uint32_t word = one.op == ir_op::AND ? ARM_AND_NUMBER : one.op == ir_op::OR ? ARM_ORR_NUMBER : ARM_EOR_NUMBER;

			arm_select_form ( s, arm_select_wide ( word, width ) | field << 10, made, left );

			return;

		}

		uint32_t word = one.op == ir_op::ADD ? ARM_ADD : one.op == ir_op::SUB ? ARM_SUB : one.op == ir_op::AND ? ARM_AND : one.op == ir_op::OR ? ARM_ORR : ARM_EOR;

		arm_select_form ( s, arm_select_wide ( word, width ), made, left, arm_select_loaded ( s, width == 8 ? static_cast < uint64_t > ( number ) : static_cast < uint32_t > ( number ), width ) );

		return;

	}

	uint32_t word = arm_select_wide ( one.op == ir_op::ADD ? ARM_ADD : one.op == ir_op::SUB ? ARM_SUB : one.op == ir_op::AND ? ARM_AND : one.op == ir_op::OR ? ARM_ORR : ARM_EOR, width );

	if ( one.op != ir_op::SUB && s.folded [ first ] && !s.folded [ second ] )
		stock::swap ( first, second );

	const ir_instruction& right = from.values [ second ];

	if ( s.folded [ second ] && right.op == ir_op::MUL ) {

		arm_fields_multiply ( s, right, made, one.op == ir_op::SUB, arm_select_given ( s, first ) );

		return;

	}

	int32_t left = arm_select_given ( s, first );

	if ( s.folded [ second ] && arm_select_is_shift ( from, right ) ) {

		uint32_t kind = right.op == ir_op::SHL ? 0u : right.op == ir_op::SHR_U ? 1u : 2u;
		uint32_t amount = static_cast < uint32_t > ( from.values [ right.b ].number ) & static_cast < uint32_t > ( width * 8 - 1 );

		arm_select_form ( s, word | kind << 22 | amount << 10, made, left, arm_select_register ( s, right.a ) );

		return;

	}

	if ( s.folded [ second ] && right.op == ir_op::NOT ) {

		arm_select_form ( s, word | ARM_INVERT, made, left, arm_select_register ( s, right.a ) );

		return;

	}

	if ( s.folded [ second ] && ( right.op == ir_op::EXTEND_S || right.op == ir_op::EXTEND_U ) ) {

		arm_select_form ( s, word | ARM_INVERT | ( right.op == ir_op::EXTEND_S ? 6u : 2u ) << 13, made, arm_select_register ( s, first ), arm_select_register ( s, right.a ) );

		return;

	}

	arm_select_form ( s, word, made, left, arm_select_given ( s, second ) );

}

void code::arm_select_multiply ( select_state& s, const ir_instruction& one, int32_t made ) {

	uint8_t width = select_size ( one.type ) == 8 ? 8 : 4;
	int64_t number = 0;

	if ( arm_select_number ( s, one.b, number ) && number != 0 && s.module->optimize ) {

		uint64_t bits = width == 8 ? static_cast < uint64_t > ( number ) : static_cast < uint32_t > ( number );

		if ( stock::bit_count ( bits ) == 1 )
			return arm_fields_up ( s, one.a, width, stock::trailing_zeros ( bits ), made );

		if ( stock::bit_count ( bits - 1 ) == 1 ) {

			int32_t left = arm_select_register ( s, one.a );

			arm_select_form ( s, arm_select_wide ( ARM_ADD, width ) | static_cast < uint32_t > ( stock::trailing_zeros ( bits - 1 ) ) << 10, made, left, left );

			return;

		}

	}

	arm_fields_multiply ( s, one, made, false, ARM_SELECT_ZERO );

}

void code::arm_select_shift ( select_state& s, const ir_instruction& one, int32_t made ) {

	uint8_t size = select_size ( one.type );
	uint8_t width = size == 8 ? 8 : 4;
	int32_t last = width * 8 - 1;
	const ir_instruction& count = s.from->values [ one.b ];
	const ir_instruction& given = s.from->values [ one.a ];

	if ( count.op == ir_op::CONSTANT && one.op == ir_op::SHL )
		return arm_fields_up ( s, one.a, width, static_cast < int32_t > ( count.number ) & last, made );

	if ( count.op == ir_op::CONSTANT && s.folded [ one.a ] && given.op == ir_op::SHL ) {

		int32_t up = arm_fields_shift ( *s.from, given );

		arm_select_form ( s, arm_select_bits ( one.op == ir_op::SHR_S, width, ( static_cast < int32_t > ( count.number ) - up ) & last, last - up ), made, arm_select_register ( s, given.a ) );

		return;

	}

	int32_t left = one.op == ir_op::SHL ? arm_select_given ( s, one.a ) : arm_select_extended ( s, one.a, one.op == ir_op::SHR_S );

	if ( count.op == ir_op::CONSTANT ) {

		int32_t shift = static_cast < int32_t > ( count.number ) & last;

		arm_select_form ( s, arm_select_bits ( one.op == ir_op::SHR_S, width, shift, last ), made, left );

		return;

	}

	arm_select_form ( s, arm_select_wide ( one.op == ir_op::SHL ? ARM_SHIFT_LEFT : one.op == ir_op::SHR_U ? ARM_SHIFT_RIGHT : ARM_SHIFT_SIGNED, width ), made, left, arm_select_register ( s, one.b ) );

}

void code::arm_select_extend ( select_state& s, const ir_instruction& one, int32_t made ) {

	const ir_instruction& source = s.from->values [ one.a ];
	uint8_t from = select_size ( source.type );
	uint8_t size = select_size ( one.type );
	bool is_signed = one.op == ir_op::EXTEND_S;

	if ( s.folded [ one.a ] && source.op == ir_op::LOAD ) {

		machine_operand place = arm_select_memory ( s, source.a, from );

		if ( is_signed )
			select_emit ( s, machine_op::ARM_LOAD_SIGNED, from, machine_register ( made, size == 8 ? 8 : 4 ), place );
		else
			select_emit ( s, machine_op::ARM_LOAD, from, machine_register ( made, from ), place );

		return;

	}

	if ( arm_fields_extend ( s, one, made ) )
		return;

	int32_t given = arm_select_given ( s, one.a );

	if ( source.type == ir_type::B && !is_signed )
		return arm_select_copy ( s, made, given, 8 );

	if ( source.type == ir_type::B )
		return static_cast < void > ( arm_select_form ( s, arm_select_wide ( ARM_SUB, size == 8 ? 8 : 4 ), made, ARM_SELECT_ZERO, given ) );

	if ( from == 4 && !is_signed ) {

		arm_select_form ( s, ARM_ORR, made, ARM_SELECT_ZERO, given );

		return;

	}

	if ( from >= size || ( !is_signed && source.op == ir_op::LOAD ) )
		return arm_select_copy ( s, made, given, 8 );

	arm_select_form ( s, arm_select_bits ( is_signed, is_signed && size == 8 ? 8 : 4, 0, from * 8 - 1 ), made, given );

}

void code::arm_select_real ( select_state& s, const ir_instruction& one, int32_t made ) {

	uint8_t size = select_size ( one.type );
	int32_t left = arm_select_register ( s, one.a );
	uint32_t word = one.op == ir_op::FADD ? ARM_FADD : one.op == ir_op::FSUB ? ARM_FSUB : one.op == ir_op::FMUL ? ARM_FMUL : ARM_FDIV;

	if ( one.op == ir_op::FNEG || one.op == ir_op::FSQRT ) {

		arm_select_form ( s, arm_select_double ( one.op == ir_op::FNEG ? ARM_FNEGATE : ARM_FROOT, size ), made, left );

		return;

	}

	int32_t right = arm_select_register ( s, one.b );

	if ( one.op == ir_op::FLEAST || one.op == ir_op::FMOST ) {

		arm_select_form ( s, arm_select_double ( ARM_FCOMPARE, size ), -1, left, right );
		arm_select_form ( s, arm_select_double ( ARM_FCHOOSE, size ) | static_cast < uint32_t > ( one.op == ir_op::FLEAST ? ARM_CC_MI : ARM_CC_GT ) << 12, made, left, right );

		return;

	}

	arm_select_form ( s, arm_select_double ( word, size ), made, left, right );

}

void code::arm_select_choose ( select_state& s, const ir_instruction& one, int32_t made ) {

	uint8_t size = select_size ( one.type );

	if ( one.type == ir_type::V128 ) {

		int32_t yes = arm_select_register ( s, one.b );
		int32_t no = arm_select_register ( s, one.c );
		int32_t condition = arm_select_register ( s, one.a );
		int32_t pick = select_split ( s );
		int32_t done = select_split ( s );

		arm_select_copy ( s, made, no, 16 );
		arm_select_jump_on ( s, condition, 4, -1, 0, done );
		arm_select_jump ( s, pick );
		s.current = pick;
		arm_select_copy ( s, made, yes, 16 );
		arm_select_jump ( s, done );
		s.current = done;

		return;

	}

	bool floating = select_float ( one.type );
	int32_t yes = floating ? arm_select_register ( s, one.b ) : arm_select_given ( s, one.b );
	int32_t no = floating ? arm_select_register ( s, one.c ) : arm_select_given ( s, one.c );
	uint32_t when = arm_select_flag_of ( s, one.a );

	if ( floating )
		arm_select_form ( s, arm_select_double ( ARM_FCHOOSE, size ) | when << 12, made, yes, no );
	else
		arm_select_form ( s, arm_select_wide ( ARM_CHOOSE, size == 8 ? 8 : 4 ) | when << 12, made, yes, no );

}

void code::arm_select_bits_of ( select_state& s, const ir_instruction& one, int32_t made ) {

	uint8_t size = select_size ( one.type );
	uint8_t width = size == 8 ? 8 : 4;
	int32_t given = size < 4 ? arm_select_extended ( s, one.a, false ) : arm_select_given ( s, one.a );
	int32_t spare = width * 8 - size * 8;

	switch ( one.op ) {

		case ir_op::COUNT_TRAILING:

			given = arm_select_made ( s, arm_select_wide ( ARM_REVERSE_BITS, width ), given );
			arm_select_form ( s, arm_select_wide ( ARM_COUNT_ZEROS, width ), made, given );

			return;

		case ir_op::COUNT_LEADING:

			if ( spare > 0 )
				arm_select_form ( s, ARM_SUB_NUMBER | static_cast < uint32_t > ( spare ) << 10, made, arm_select_made ( s, ARM_COUNT_ZEROS, given ) );
			else
				arm_select_form ( s, arm_select_wide ( ARM_COUNT_ZEROS, width ), made, given );

			return;

		case ir_op::REVERSE_BYTES:
		case ir_op::REVERSE_BITS: {

			uint32_t word = one.op == ir_op::REVERSE_BITS ? arm_select_wide ( ARM_REVERSE_BITS, width ) : width == 8 ? ARM_REVERSE_BYTES_WIDE : ARM_REVERSE_BYTES;

			if ( spare > 0 )
				arm_select_form ( s, arm_select_bits ( false, 4, spare, 31 ), made, arm_select_made ( s, word, given ) );
			else
				arm_select_form ( s, word, made, given );

			return;

		}

		default: {

			int32_t lanes = machine_new_register ( *s.into, MACHINE_SCALAR );

			if ( given == ARM_SELECT_ZERO )
				given = arm_select_loaded ( s, 0, 4 );

			arm_select_form ( s, width == 8 ? ARM_FTAKE_WIDE : ARM_FTAKE_SHORT, lanes, given );
			arm_select_form ( s, ARM_COUNT_BITS, lanes, lanes );
			arm_select_form ( s, ARM_ADD_ACROSS, lanes, lanes );
			arm_select_form ( s, ARM_FGIVE_SHORT, made, lanes );

			return;

		}

	}

}

void code::arm_select_copy_memory ( select_state& s, const ir_instruction& one ) {

	bool lasting = ( one.flags & IR_VOLATILE ) != 0;
	int64_t size = one.number;
	int64_t done = 0;

	if ( size > ARM_SELECT_MOST_MOVED ) {

		int32_t to = arm_select_register ( s, one.a );
		int32_t from = arm_select_register ( s, one.b );

		arm_select_copy ( s, ARM_X9, to, 8 );
		arm_select_copy ( s, ARM_X10, from, 8 );
		select_emit ( s, machine_op::ARM_NUMBER, 8, machine_register ( ARM_X11, 8 ), machine_immediate ( size / ARM_SELECT_LOOP_STEP, 8 ) );

		machine_instruction& loop = select_emit ( s, machine_op::ARM_COPY_LOOP, 8, machine_operand ( ), machine_operand ( ) );

		loop.reads = 1ull << ARM_X9 | 1ull << ARM_X10 | 1ull << ARM_X11;
		loop.clobbers = loop.reads | 1ull << ARM_V31 | 1ull << ( ARM_V31 - 1 );
		done = size / ARM_SELECT_LOOP_STEP * ARM_SELECT_LOOP_STEP;

	}

	if ( done == size )
		return;

	machine_operand to = arm_select_memory ( s, one.a, 1 );
	machine_operand from = arm_select_memory ( s, one.b, 1 );

	while ( done < size ) {

		int64_t left = size - done;
		uint8_t chunk = left >= 16 ? 16 : left >= 8 ? 8 : left >= 4 ? 4 : left >= 2 ? 2 : 1;
		int32_t parts = left >= 32 ? 2 : 1;
		int32_t data [ 2 ];

		for ( int32_t i = 0; i < parts; i++ ) {

			data [ i ] = machine_new_register ( *s.into, chunk == 16 ? MACHINE_LANES : MACHINE_GENERAL );
			select_emit ( s, machine_op::ARM_LOAD, chunk, machine_register ( data [ i ], chunk ), arm_select_moved ( s, from, done + i * chunk, chunk ) ).steady = lasting;

		}

		for ( int32_t i = 0; i < parts; i++ )
			select_emit ( s, machine_op::ARM_STORE, chunk, arm_select_moved ( s, to, done + i * chunk, chunk ), machine_register ( data [ i ], chunk ) ).steady = lasting;

		done += parts * chunk;

	}

}

void code::arm_select_zero_memory ( select_state& s, const ir_instruction& one ) {

	bool lasting = ( one.flags & IR_VOLATILE ) != 0;
	int64_t size = one.number;
	int64_t done = 0;

	if ( size > ARM_SELECT_MOST_MOVED ) {

		int32_t to = arm_select_register ( s, one.a );

		arm_select_copy ( s, ARM_X9, to, 8 );
		select_emit ( s, machine_op::ARM_REAL, 8, machine_register ( ARM_V31 - 1, 8 ), machine_immediate ( 0, 8 ) );
		select_emit ( s, machine_op::ARM_NUMBER, 8, machine_register ( ARM_X11, 8 ), machine_immediate ( size / ARM_SELECT_LOOP_STEP, 8 ) );

		machine_instruction& loop = select_emit ( s, machine_op::ARM_ZERO_LOOP, 8, machine_operand ( ), machine_operand ( ) );

		loop.reads = 1ull << ARM_X9 | 1ull << ARM_X11 | 1ull << ( ARM_V31 - 1 );
		loop.clobbers = 1ull << ARM_X9 | 1ull << ARM_X11;
		done = size / ARM_SELECT_LOOP_STEP * ARM_SELECT_LOOP_STEP;

	}

	if ( done == size )
		return;

	machine_operand to = arm_select_memory ( s, one.a, 1 );
	int32_t zero = -1;

	if ( size - done >= 16 ) {

		zero = machine_new_register ( *s.into, MACHINE_LANES );
		select_emit ( s, machine_op::ARM_REAL, 8, machine_register ( zero, 16 ), machine_immediate ( 0, 8 ) );

	}

	while ( done < size ) {

		int64_t left = size - done;
		uint8_t chunk = left >= 16 ? 16 : left >= 8 ? 8 : left >= 4 ? 4 : left >= 2 ? 2 : 1;

		select_emit ( s, machine_op::ARM_STORE, chunk, arm_select_moved ( s, to, done, chunk ), machine_register ( chunk == 16 ? zero : -1, chunk ) ).steady = lasting;
		done += chunk;

	}

}

void code::arm_select_returned ( select_state& s, uint16_t flags, int32_t address, bool returning, uint64_t& reads ) {

	bool floats = ( flags & IR_PIECES ) != 0;
	uint8_t size = static_cast < uint8_t > ( ir_returned_size ( flags ) );
	machine_operand place = arm_select_memory ( s, address, 1 );

	for ( int32_t i = 0; i < ir_returned_count ( flags ); i++ ) {

		int32_t reg = floats ? ARM_V0 + i : i;
		machine_operand here = arm_select_moved ( s, place, i * size, size );

		if ( returning )
			select_emit ( s, machine_op::ARM_LOAD, size, machine_register ( reg, size ), here );
		else
			select_emit ( s, machine_op::ARM_STORE, size, here, machine_register ( reg, size ) );

		reads |= 1ull << reg;

	}

}

void code::arm_select_call ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	const machine_rules& rules = s.into->rules;
	stock::list < int32_t > registers;
	machine_places used;
	uint64_t reads = 0;
	int32_t callee = -1;

	for ( int32_t i = 0; i < one.count; i++ )
		registers.push ( arm_select_given ( s, s.from->operands [ one.first + i ] ) );

	if ( ( one.flags & IR_DIRECT ) == 0 )
		callee = arm_select_register ( s, one.a );

	stock::list < int32_t > targets;

	for ( int32_t i = 0; i < one.count; i++ ) {

		ir_type type = s.from->values [ s.from->operands [ one.first + i ] ].type;
		uint8_t size = select_size ( type );

		if ( i == 0 && ( one.flags & IR_PLACED ) ) {

			targets.push ( ARM_X8 );

			continue;

		}

		machine_operand place = machine_memory ( ARM_SP, 8 * used.stacked, size );

		targets.push ( machine_next_place ( rules, used, select_float ( type ) ) );

		if ( targets [ i ] < 0 )
			select_emit ( s, machine_op::ARM_STORE, size, place, machine_register ( registers [ i ] >= 0 ? registers [ i ] : -1, size ) );

	}

	for ( int32_t i = 0; i < one.count; i++ ) {

		if ( targets [ i ] < 0 )
			continue;

		arm_select_copy ( s, targets [ i ], registers [ i ], targets [ i ] >= ARM_V0 ? 16 : 8 );
		reads |= 1ull << targets [ i ];

	}

	machine_instruction& call = select_emit ( s, machine_op::CALL, 8, ( one.flags & IR_DIRECT ) ? machine_symbol_memory ( static_cast < int32_t > ( one.number ), 0, 8 ) : machine_register ( callee, 8 ), machine_operand ( ) );

	call.condition = ( one.flags & IR_DIRECT ) ? 1 : 0;
	call.reads = reads;
	call.clobbers = rules.volatiles;

	if ( one.flags & IR_INVOKE )
		select_unwind ( s, call, static_cast < int32_t > ( one.extra ) );

	s.into->calls = true;

	int64_t outgoing = 8 * used.stacked;

	if ( outgoing > s.into->outgoing )
		s.into->outgoing = outgoing;

	if ( one.flags & IR_WIDE )
		arm_select_returned ( s, one.flags, one.c, false, reads );

	if ( one.type == ir_type::NONE )
		return;

	int32_t result = select_vreg ( s, value );

	if ( select_float ( one.type ) )
		arm_select_copy ( s, result, ARM_V0, 16 );
	else if ( one.type == ir_type::B )
		arm_select_form ( s, arm_select_bits ( false, 4, 0, 7 ), result, ARM_X0 );
	else
		arm_select_copy ( s, result, ARM_X0, 8 );

}

void code::arm_select_return ( select_state& s, const ir_instruction& one ) {

	uint64_t reads = 0;

	s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );

	if ( one.flags & IR_WIDE ) {

		arm_select_returned ( s, one.flags, one.a, true, reads );

	} else if ( one.a >= 0 ) {

		bool floating = select_float ( s.from->values [ one.a ].type );
		int32_t source = arm_select_register ( s, one.a );
		int32_t into = floating ? ARM_V0 : ARM_X0;

		s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
		arm_select_copy ( s, into, source, floating ? 16 : 8 );
		reads = 1ull << into;

	}

	select_emit ( s, machine_op::RET, 8, machine_operand ( ), machine_operand ( ) ).reads = reads;

}

void code::arm_select_listing ( select_state& s, const ir_instruction& one ) {

	const ir_listing& listing = s.from->listings [ static_cast < int32_t > ( one.number ) ];
	int32_t inputs = listing.inputs.count ( );
	stock::list < int32_t > given;
	stock::list < machine_operand > targets;
	uint64_t reads = 0;
	uint64_t writes = 0;

	for ( int32_t i = 0; i < inputs; i++ )
		given.push ( arm_select_register ( s, s.from->operands [ one.first + i ] ) );

	for ( int32_t i = 0; i < listing.outputs.count ( ); i++ ) {

		targets.push ( arm_select_memory ( s, s.from->operands [ one.first + inputs + i ], select_size ( listing.stored [ i ] ) ) );
		writes |= 1ull << listing.outputs [ i ];

	}

	for ( int32_t i = 0; i < inputs; i++ ) {

		arm_select_copy ( s, listing.inputs [ i ], given [ i ], listing.inputs [ i ] >= ARM_V0 ? 16 : 8 );
		reads |= 1ull << listing.inputs [ i ];

	}

	machine_instruction& made = select_emit ( s, machine_op::RAW, 8, machine_operand ( ), machine_operand ( ) );

	made.target = static_cast < int32_t > ( one.number );
	made.reads = reads;
	made.clobbers = listing.clobbers | writes;

	for ( int32_t i = 0; i < targets.count ( ); i++ )
		select_emit ( s, machine_op::ARM_STORE, targets [ i ].size, targets [ i ], machine_register ( listing.outputs [ i ], targets [ i ].size ) );

}

void code::arm_select_thread ( select_state& s, const ir_instruction& one, int32_t made ) {

	if ( one.extra < 0 ) {

		bool outside = !s.module->symbols [ static_cast < int32_t > ( one.number ) ].defined;

		select_emit ( s, machine_op::ARM_THREAD, 8, machine_register ( made, 8 ), outside ? machine_immediate ( 0, 8 ) : machine_operand ( ) ).target = static_cast < int32_t > ( one.number );

		return;

	}

	int32_t index = machine_new_register ( *s.into, MACHINE_GENERAL );
	int32_t blocks = machine_new_register ( *s.into, MACHINE_GENERAL );
	machine_operand block = machine_memory ( blocks, 0, 8 );

	block.index = index;
	block.scale = 8;
	select_emit ( s, machine_op::ARM_LOAD, 4, machine_register ( index, 4 ), machine_symbol_memory ( static_cast < int32_t > ( one.extra ), 0, 4 ) );
	select_emit ( s, machine_op::ARM_LOAD, 8, machine_register ( blocks, 8 ), machine_memory ( ARM_X18, ARM_ENCODE_THREAD_BLOCK, 8 ) );
	select_emit ( s, machine_op::ARM_LOAD, 8, machine_register ( blocks, 8 ), block );
	select_emit ( s, machine_op::ARM_THREAD, 8, machine_register ( made, 8 ), machine_register ( blocks, 8 ) ).target = static_cast < int32_t > ( one.number );

}

void code::arm_select_instruction ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	uint8_t size = select_size ( one.type );

	if ( s.folded [ value ] )
		return;

	switch ( one.op ) {

		case ir_op::COPY:

			arm_select_copy ( s, select_vreg ( s, value ), arm_select_register ( s, one.a ), select_float ( one.type ) ? 16 : 8 );

			return;

		case ir_op::LOAD: {

			int32_t made = select_vreg ( s, value );

			if ( ( one.flags & IR_ORDERED ) && !select_float ( one.type ) )
				select_emit ( s, machine_op::ARM_LOAD_FIRST, size, machine_register ( made, size ), machine_memory ( arm_select_register ( s, one.a ), 0, size ) );
			else
				select_emit ( s, machine_op::ARM_LOAD, size, machine_register ( made, size ), arm_select_memory ( s, one.a, size ) ).steady = ( one.flags & IR_VOLATILE ) != 0;

			return;

		}

		case ir_op::STORE: {

			const ir_instruction& stored = s.from->values [ one.b ];
			uint8_t stored_size = select_size ( stored.type );
			bool zero = stored.op == ir_op::CONSTANT && stored_size <= 8 && ( select_float ( stored.type ) ? ( stored_size == 4 ? static_cast < uint32_t > ( stored.number ) == 0 : stored.number == 0 ) : arm_select_number_of ( stored ) == 0 );
			int32_t source = zero ? -1 : arm_select_register ( s, one.b );

			if ( ( one.flags & IR_ORDERED ) && !select_float ( stored.type ) )
				select_emit ( s, machine_op::ARM_STORE_LAST, stored_size, machine_memory ( arm_select_register ( s, one.a ), 0, stored_size ), machine_register ( source, stored_size ) );
			else
				select_emit ( s, machine_op::ARM_STORE, stored_size, arm_select_memory ( s, one.a, stored_size ), machine_register ( source, stored_size ) ).steady = ( one.flags & IR_VOLATILE ) != 0;

			return;

		}

		case ir_op::COPY_MEMORY:

			arm_select_copy_memory ( s, one );

			return;

		case ir_op::ZERO_MEMORY:

			arm_select_zero_memory ( s, one );

			return;

		case ir_op::ADD:
		case ir_op::SUB:
		case ir_op::AND:
		case ir_op::OR:
		case ir_op::XOR:

			arm_select_sum ( s, one, select_vreg ( s, value ) );

			return;

		case ir_op::MUL:

			arm_select_multiply ( s, one, select_vreg ( s, value ) );

			return;

		case ir_op::DIV_S:
		case ir_op::DIV_U:
		case ir_op::REM_S:
		case ir_op::REM_U:

			arm_dividing_run ( s, one, select_vreg ( s, value ) );

			return;

		case ir_op::SHL:
		case ir_op::SHR_U:
		case ir_op::SHR_S:

			arm_select_shift ( s, one, select_vreg ( s, value ) );

			return;

		case ir_op::NEG:

			if ( s.folded [ one.a ] ) {

				const ir_instruction& moved = s.from->values [ one.a ];
				uint32_t kind = moved.op == ir_op::SHL ? 0u : moved.op == ir_op::SHR_U ? 1u : 2u;

				arm_select_form ( s, arm_select_wide ( ARM_SUB, size ) | kind << 22 | static_cast < uint32_t > ( arm_fields_shift ( *s.from, moved ) ) << 10, select_vreg ( s, value ), ARM_SELECT_ZERO, arm_select_register ( s, moved.a ) );

				return;

			}

			arm_select_form ( s, arm_select_wide ( ARM_SUB, size == 8 ? 8 : 4 ), select_vreg ( s, value ), ARM_SELECT_ZERO, arm_select_register ( s, one.a ) );

			return;

		case ir_op::NOT:

			if ( one.type == ir_type::B )
				arm_select_form ( s, ARM_EOR_NUMBER, select_vreg ( s, value ), arm_select_register ( s, one.a ) );
			else
				arm_select_form ( s, arm_select_wide ( ARM_ORR | ARM_INVERT, size == 8 ? 8 : 4 ), select_vreg ( s, value ), ARM_SELECT_ZERO, arm_select_register ( s, one.a ) );

			return;

		case ir_op::FADD:
		case ir_op::FSUB:
		case ir_op::FMUL:
		case ir_op::FDIV:
		case ir_op::FLEAST:
		case ir_op::FMOST:
		case ir_op::FNEG:
		case ir_op::FSQRT:

			arm_select_real ( s, one, select_vreg ( s, value ) );

			return;

		case ir_op::LANES:

			arm_lanes_run ( s, value );

			return;

		case ir_op::EQ:
		case ir_op::NE:
		case ir_op::LT_S:
		case ir_op::LE_S:
		case ir_op::GT_S:
		case ir_op::GE_S:
		case ir_op::LT_U:
		case ir_op::LE_U:
		case ir_op::GT_U:
		case ir_op::GE_U:
		case ir_op::FEQ:
		case ir_op::FNE:
		case ir_op::FLT:
		case ir_op::FLE:
		case ir_op::FGT:
		case ir_op::FGE: {

			uint32_t when = arm_select_flags ( s, one );

			arm_select_form ( s, ARM_CHOOSE_NEXT | ( when ^ 1u ) << 12, select_vreg ( s, value ), ARM_SELECT_ZERO, ARM_SELECT_ZERO );

			return;

		}

		case ir_op::EXTEND_S:
		case ir_op::EXTEND_U:

			arm_select_extend ( s, one, select_vreg ( s, value ) );

			return;

		case ir_op::TRUNCATE:

			if ( one.type == ir_type::B )
				arm_select_form ( s, ARM_AND_NUMBER, select_vreg ( s, value ), arm_select_register ( s, one.a ) );
			else
				arm_select_copy ( s, select_vreg ( s, value ), arm_select_register ( s, one.a ), 8 );

			return;

		case ir_op::BITS: {

			bool into = select_float ( one.type );
			bool given = select_float ( s.from->values [ one.a ].type );
			int32_t source = arm_select_register ( s, one.a );

			if ( into == given )
				arm_select_copy ( s, select_vreg ( s, value ), source, into ? 16 : 8 );
			else if ( into )
				arm_select_form ( s, size == 8 ? ARM_FTAKE_WIDE : ARM_FTAKE_SHORT, select_vreg ( s, value ), source );
			else
				arm_select_form ( s, size == 8 ? ARM_FGIVE_WIDE : ARM_FGIVE_SHORT, select_vreg ( s, value ), source );

			return;

		}

		case ir_op::INT_TO_FLOAT_S:
		case ir_op::INT_TO_FLOAT_U: {

			bool is_signed = one.op == ir_op::INT_TO_FLOAT_S;
			uint8_t from = select_size ( s.from->values [ one.a ].type );
			int32_t source = arm_select_extended ( s, one.a, is_signed );

			arm_select_form ( s, arm_select_double ( arm_select_wide ( is_signed ? ARM_FFROM_SIGNED : ARM_FFROM_UNSIGNED, from == 8 ? 8 : 4 ), size ), select_vreg ( s, value ), source );

			return;

		}

		case ir_op::FLOAT_TO_INT_S:
		case ir_op::FLOAT_TO_INT_U: {

			bool is_signed = one.op == ir_op::FLOAT_TO_INT_S;
			uint8_t from = select_size ( s.from->values [ one.a ].type );

			arm_select_form ( s, arm_select_double ( arm_select_wide ( is_signed ? ARM_FTO_SIGNED : ARM_FTO_UNSIGNED, size == 8 ? 8 : 4 ), from ), select_vreg ( s, value ), arm_select_register ( s, one.a ) );

			return;

		}

		case ir_op::FLOAT_WIDEN:
		case ir_op::FLOAT_NARROW:

			arm_select_form ( s, one.op == ir_op::FLOAT_WIDEN ? ARM_FWIDEN : ARM_FNARROW, select_vreg ( s, value ), arm_select_register ( s, one.a ) );

			return;

		case ir_op::SELECT:

			arm_select_choose ( s, one, select_vreg ( s, value ) );

			return;

		case ir_op::CALL:

			if ( arm_known_call ( s, value ) )
				return;

			arm_select_call ( s, value );

			return;

		case ir_op::RETURN:

			arm_select_return ( s, one );

			return;

		case ir_op::ATOMIC_CAS:
		case ir_op::ATOMIC_SWAP:
		case ir_op::ATOMIC_ADD: {

			bool compares = one.op == ir_op::ATOMIC_CAS;
			machine_operand made = machine_register ( select_vreg ( s, value ), size );
			machine_operand at = machine_register ( arm_select_register ( s, one.a ), 8 );
			int32_t given = arm_select_given ( s, compares ? one.c : one.b );
			int32_t before = compares ? arm_select_given ( s, one.b ) : -1;

			at.index = given >= 0 ? given : -1;
			made.index = before >= 0 ? before : -1;
			select_emit ( s, machine_op::ARM_ATOMIC, size, made, at ).target = compares ? ARM_ENCODE_COMPARE : one.op == ir_op::ATOMIC_ADD ? ARM_ENCODE_CHANGE : ARM_ENCODE_SWAP;

			return;

		}

		case ir_op::PAUSE:

			select_emit ( s, machine_op::PAUSE, 8, machine_operand ( ), machine_operand ( ) );

			return;

		case ir_op::FENCE:

			select_emit ( s, machine_op::MFENCE, 8, machine_operand ( ), machine_operand ( ) );

			return;

		case ir_op::GUARD:

			select_unwind ( s, select_emit ( s, machine_op::NOP, 8, machine_operand ( ), machine_operand ( ) ), static_cast < int32_t > ( one.extra ) );

			return;

		case ir_op::SEGMENT_LOAD:

			select_emit ( s, machine_op::ARM_LOAD, size, machine_register ( select_vreg ( s, value ), size ), machine_memory ( ARM_X18, one.number, size ) );

			return;

		case ir_op::COUNT_LEADING:
		case ir_op::COUNT_TRAILING:
		case ir_op::COUNT_ONES:
		case ir_op::REVERSE_BYTES:
		case ir_op::REVERSE_BITS:

			arm_select_bits_of ( s, one, select_vreg ( s, value ) );

			return;

		case ir_op::MUL_HIGH_S:
		case ir_op::MUL_HIGH_U:

			arm_select_form ( s, one.op == ir_op::MUL_HIGH_S ? ARM_MULTIPLY_HIGH_SIGNED : ARM_MULTIPLY_HIGH_UNSIGNED, select_vreg ( s, value ), arm_select_given ( s, one.a ), arm_select_given ( s, one.b ) );

			return;

		case ir_op::THREAD_ADDRESS:

			arm_select_thread ( s, one, select_vreg ( s, value ) );

			return;

		case ir_op::REST_ADDRESS:

			select_emit ( s, machine_op::ARM_ADDRESS, 8, machine_register ( select_vreg ( s, value ), 8 ), s.into->homed ? select_incoming ( -ARM_SELECT_REST_INTEGERS, 8 ) : machine_slot_memory ( s.rest_slot, 0, 8 ) );

			return;

		case ir_op::LISTING:

			arm_select_listing ( s, one );

			return;

		case ir_op::SET_STACK:

			arm_select_copy ( s, ARM_SP, one.a >= 0 ? arm_select_register ( s, one.a ) : ARM_X29, 8 );

			return;

		case ir_op::TAKE_STACK: {

			machine_operand above = machine_memory ( ARM_SP, 0, 8 );

			above.slot = MACHINE_ABOVE_OUTGOING;
			arm_select_form ( s, ARM_ENCODE_WIDE | 0x4B206000u, ARM_SP, ARM_SP, arm_select_register ( s, one.a ) );
			select_emit ( s, machine_op::ARM_ADDRESS, 8, machine_register ( select_vreg ( s, value ), 8 ), above );

			return;

		}

		case ir_op::TRAP:

			s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
			select_emit ( s, machine_op::UD2, 8, one.number > 0 ? machine_immediate ( one.number - 1, 4 ) : machine_operand ( ), machine_operand ( ) );

			return;

		case ir_op::JUMP:

			s.terminator [ one.block ] = s.into->blocks [ s.current ].code.count ( );
			arm_select_jump ( s, s.first_block [ static_cast < int32_t > ( one.number ) ] );

			return;

		case ir_op::BRANCH:

			arm_select_branch ( s, one );

			return;

		default:

			return;

	}

}

void code::arm_select_arguments ( select_state& s ) {

	const ir_function& from = *s.from;
	const machine_rules& rules = s.into->rules;
	stock::list < int32_t > registers;
	stock::list < int64_t > offsets;
	machine_places used;
	bool takes_rest = false;

	for ( int32_t i = 0; i < from.parameters.count ( ); i++ ) {

		offsets.push ( 8 * used.stacked );
		registers.push ( i == 0 && ( from.returning & IR_PLACED ) ? ARM_X8 : machine_next_place ( rules, used, select_float ( from.parameters [ i ] ) ) );

	}

	for ( const ir_instruction& one : from.values )
		takes_rest = takes_rest || one.op == ir_op::REST_ADDRESS;

	if ( takes_rest )
		arm_select_rest ( s, used );

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		const ir_instruction& one = from.values [ v ];

		if ( one.op != ir_op::PARAMETER )
			continue;

		int32_t index = static_cast < int32_t > ( one.number );
		int32_t made = select_vreg ( s, v );
		uint8_t size = select_size ( one.type );
		int32_t given = registers [ index ];

		if ( given < 0 )
			select_emit ( s, machine_op::ARM_LOAD, size, machine_register ( made, size ), select_incoming ( offsets [ index ], size ) );
		else if ( one.type == ir_type::B )
			arm_select_form ( s, arm_select_bits ( false, 4, 0, 7 ), made, given );
		else
			arm_select_copy ( s, made, given, select_float ( one.type ) ? 16 : 8 );

	}

}

void code::arm_select_rest ( select_state& s, const machine_places& named ) {

	const machine_rules& rules = s.into->rules;

	if ( s.module->system == os::system_kind::WINDOWS ) {

		s.into->homed = true;

		for ( int32_t i = named.integers; i < rules.integer_count; i++ )
			select_emit ( s, machine_op::ARM_STORE, 8, select_incoming ( 8 * i - ARM_SELECT_REST_INTEGERS, 8 ), machine_register ( i, 8 ) );

		return;

	}

	machine_slot& area = s.into->slots.emplace ( );

	area.size = ARM_SELECT_REST_INTEGERS + ARM_SELECT_REST_FLOATS;
	area.align = 16;
	s.rest_slot = s.into->slots.count ( ) - 1;

	for ( int32_t i = named.integers; i < rules.integer_count; i++ )
		select_emit ( s, machine_op::ARM_STORE, 8, machine_slot_memory ( s.rest_slot, 8 * i, 8 ), machine_register ( i, 8 ) );

	for ( int32_t i = named.floats; i < rules.float_count; i++ )
		select_emit ( s, machine_op::ARM_STORE, 16, machine_slot_memory ( s.rest_slot, ARM_SELECT_REST_INTEGERS + 16 * i, 16 ), machine_register ( ARM_V0 + i, 16 ) );

}

void code::arm_select_landing ( select_state& s ) {

	select_emit ( s, machine_op::ARM_STORE, 8, machine_slot_memory ( s.into->exception_slot, 0, 8 ), machine_register ( ARM_X0, 8 ) );
	select_emit ( s, machine_op::ARM_STORE, 4, machine_slot_memory ( s.into->exception_slot, 8, 4 ), machine_register ( ARM_X1, 4 ) );

}

bool code::arm_select_near ( const select_state& s, int32_t value, const ir_instruction& user ) {

	const ir_instruction& one = s.from->values [ value ];

	return s.uses [ value ] == 1 && one.block == user.block && !s.folded [ value ];

}

void code::arm_select_addresses ( select_state& s ) {

	const ir_function& from = *s.from;
	stock::list < int32_t > wanted = s.uses;
	stock::list < uint8_t > sizes;
	stock::list < uint8_t > far;
	stock::list < int32_t > scaled;

	auto take = [ & ] ( int32_t address, const ir_instruction& user, uint8_t size, bool steps ) {

		const ir_instruction& one = from.values [ address ];

		wanted [ address ]--;

		if ( one.block != user.block )
			far [ address ] = 1;

		sizes [ address ] = steps || ( sizes [ address ] != 0 && sizes [ address ] != size ) ? 0xFF : size;

	};

	sizes.fill ( from.values.count ( ), 0 );
	far.fill ( from.values.count ( ), 0 );

	for ( const ir_block& block : from.blocks ) {

		for ( int32_t at : block.code ) {

			const ir_instruction& one = from.values [ at ];
			bool moves = ( one.op == ir_op::COPY_MEMORY || one.op == ir_op::ZERO_MEMORY ) && one.number <= ARM_SELECT_MOST_MOVED;
			bool ordered = ( one.flags & IR_ORDERED ) != 0;

			if ( one.op == ir_op::LOAD && !ordered )
				take ( one.a, one, select_size ( one.type ), false );
			else if ( one.op == ir_op::STORE && !ordered )
				take ( one.a, one, select_size ( from.values [ one.b ].type ), false );
			else if ( moves )
				take ( one.a, one, 1, true );

			if ( moves && one.op == ir_op::COPY_MEMORY )
				take ( one.b, one, 1, true );

		}

	}

	auto summed = [ & ] ( int32_t v ) {

		const ir_instruction& one = from.values [ v ];

		return one.op == ir_op::ADD && one.type == ir_type::I64 && one.block >= 0 && wanted [ v ] == 0 && s.uses [ v ] != 0;

	};

	auto scales = [ & ] ( int32_t v ) {

		const ir_instruction& one = from.values [ v ];
		const ir_instruction& index = from.values [ one.b ];
		int64_t factor = 0;

		if ( far [ v ] || sizes [ v ] == 0xFF || sizes [ v ] < 2 || index.block != one.block || ( index.op != ir_op::MUL && index.op != ir_op::SHL ) || !arm_select_number ( s, index.b, factor ) )
			return false;

		return ( index.op == ir_op::MUL ? factor : 1ll << ( factor & 63 ) ) == sizes [ v ];

	};

	scaled.fill ( from.values.count ( ), 0 );

	for ( int32_t v = 0; v < from.values.count ( ); v++ )
		if ( summed ( v ) && scales ( v ) )
			scaled [ from.values [ v ].b ]++;

	for ( int32_t v = 0; v < from.values.count ( ); v++ ) {

		const ir_instruction& one = from.values [ v ];
		int64_t number = 0;

		if ( !summed ( v ) )
			continue;

		if ( arm_select_number ( s, one.b, number ) ) {

			const ir_op left = from.values [ one.a ].op;
			bool placed = ( select_is_place ( left ) || left == ir_op::SYMBOL ) && machine_fits_32 ( number );

			s.folded [ v ] = placed || arm_encode_reaches ( number, sizes [ v ] == 0xFF ? 1 : sizes [ v ] ) ? 1 : 0;

			continue;

		}

		if ( far [ v ] || sizes [ v ] == 0xFF || from.values [ one.b ].op == ir_op::SYMBOL || select_is_place ( from.values [ one.b ].op ) )
			continue;

		s.folded [ v ] = 1;

		const ir_instruction& index = from.values [ one.b ];
		int32_t inner = one.b;

		if ( scales ( v ) && scaled [ one.b ] == s.uses [ one.b ] ) {

			s.folded [ one.b ] = 1;
			inner = index.a;

		}

		const ir_instruction& extend = from.values [ inner ];

		if ( ( extend.op == ir_op::EXTEND_S || extend.op == ir_op::EXTEND_U ) && select_size ( from.values [ extend.a ].type ) == 4 && arm_select_near ( s, inner, inner == one.b ? one : index ) )
			s.folded [ inner ] = 1;

	}

}

void code::arm_select_combine ( select_state& s ) {

	const ir_function& from = *s.from;

	auto combines = [ & ] ( const ir_instruction& one, int32_t value ) {

		const ir_instruction& given = from.values [ value ];
		bool sums = one.op == ir_op::ADD || one.op == ir_op::SUB;
		int64_t number = 0;

		if ( !arm_select_near ( s, value, one ) || given.type != one.type )
			return false;

		if ( arm_select_is_shift ( from, given ) )
			return from.values [ given.a ].op != ir_op::CONSTANT && !s.folded [ given.a ];

		if ( given.op == ir_op::NOT && !sums )
			return true;

		if ( given.op == ir_op::MUL && sums )
			return !arm_select_number ( s, given.b, number ) && !arm_select_number ( s, given.a, number );

		return sums && one.type == ir_type::I64 && ( given.op == ir_op::EXTEND_S || given.op == ir_op::EXTEND_U ) && from.values [ given.a ].type == ir_type::I32 && from.values [ given.a ].op != ir_op::CONSTANT;

	};

	for ( const ir_block& block : from.blocks ) {

		for ( int32_t at : block.code ) {

			const ir_instruction& one = from.values [ at ];
			bool sums = one.op == ir_op::ADD || one.op == ir_op::SUB || one.op == ir_op::AND || one.op == ir_op::OR || one.op == ir_op::XOR;
			int64_t number = 0;

			if ( ( one.op == ir_op::EQ || one.op == ir_op::NE ) && arm_select_number ( s, one.b, number ) && number == 0 && from.values [ one.a ].op == ir_op::AND && select_size ( from.values [ one.a ].type ) >= 4 && arm_select_near ( s, one.a, one ) && from.values [ from.values [ one.a ].a ].op != ir_op::CONSTANT ) {

				const ir_instruction& tested = from.values [ one.a ];

				if ( !s.folded [ tested.a ] && !s.folded [ tested.b ] )
					s.folded [ one.a ] = 1;

				continue;

			}

			if ( arm_fields_combine ( s, at ) )
				continue;

			if ( !sums || select_size ( one.type ) < 4 || s.folded [ at ] || arm_select_number ( s, one.b, number ) || arm_select_number ( s, one.a, number ) )
				continue;

			if ( combines ( one, one.b ) )
				s.folded [ one.b ] = 1;
			else if ( one.op != ir_op::SUB && combines ( one, one.a ) )
				s.folded [ one.a ] = 1;

		}

	}

}

void code::arm_select_loads ( select_state& s ) {

	const ir_function& from = *s.from;
	stock::list < int32_t > read_after;
	int32_t writes = 0;

	read_after.fill ( from.values.count ( ), -1 );

	for ( const ir_block& block : from.blocks ) {

		writes++;

		for ( int32_t at : block.code ) {

			const ir_instruction& one = from.values [ at ];

			if ( one.op == ir_op::LOAD && ( one.flags & ( IR_VOLATILE | IR_ORDERED ) ) == 0 && s.uses [ at ] == 1 )
				read_after [ at ] = writes;

			if ( ( one.op == ir_op::EXTEND_S || one.op == ir_op::EXTEND_U ) && !s.folded [ at ] && read_after [ one.a ] == writes && from.values [ one.a ].type != ir_type::B )
				s.folded [ one.a ] = 1;

			if ( one.op != ir_op::LOAD && ir_has_effect ( one.op ) && !ir_is_terminator ( one.op ) )
				writes++;

		}

	}

}