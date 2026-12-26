#include "code/compile/back/arm64/arm_lanes/arm_lanes.h"

void code::arm_lanes_keep ( select_state& s, uint32_t word, int32_t made, int32_t left, int32_t right ) {

	machine_operand given = machine_register ( left, 8 );

	given.index = right;
	select_emit ( s, machine_op::ARM_FORM_KEEP, 8, machine_register ( made, 8 ), given ).target = static_cast < int32_t > ( word );

}

void code::arm_lanes_run ( select_state& s, int32_t value ) {

	const ir_instruction& one = s.from->values [ value ];
	int32_t made = select_vreg ( s, value );
	int32_t left = one.a >= 0 ? arm_select_register ( s, one.a ) : -1;
	int32_t right = one.b >= 0 ? arm_select_register ( s, one.b ) : -1;
	uint32_t word = 0;

	if ( one.number & IR_LANES_KEPT ) {

		int32_t kept = machine_new_register ( *s.into, select_kind ( one.type ) );

		arm_select_copy ( s, kept, arm_select_register ( s, one.c ), 16 );
		arm_lanes_keep ( s, static_cast < uint32_t > ( one.number ), kept, left, right );
		arm_select_copy ( s, made, kept, 16 );

		return;

	}

	if ( one.number & IR_LANES_DIRECT ) {

		arm_select_form ( s, static_cast < uint32_t > ( one.number ), made, left, right );

		return;

	}

	switch ( one.number & IR_LANES_OPCODE ) {

		case 0x58: word = ARM_LANES_FADD; break;
		case 0x5C: word = ARM_LANES_FSUB; break;
		case 0x59: word = ARM_LANES_FMUL; break;
		case 0x5E: word = ARM_LANES_FDIV; break;
		case 0x51: word = ARM_LANES_FROOT; break;
		case 0x57: word = ARM_LANES_FLIP; break;
		case 0x14: word = ARM_LANES_JOIN; break;
		case 0x70: word = ARM_LANES_SECOND; break;

		default: {

			bool least = ( one.number & IR_LANES_OPCODE ) == 0x5D;
			int32_t mask = machine_new_register ( *s.into, MACHINE_SCALAR );

			arm_select_form ( s, ARM_LANES_FMORE, mask, least ? right : left, least ? left : right );
			arm_lanes_keep ( s, ARM_LANES_CHOOSE, mask, left, right );
			arm_select_copy ( s, made, mask, 16 );

			return;

		}

	}

	arm_select_form ( s, word, made, left, right );

}