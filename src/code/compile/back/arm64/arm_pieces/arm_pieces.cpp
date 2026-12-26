#include "code/compile/back/arm64/arm_pieces/arm_pieces.h"
#include "code/compile/back/arm64/arm_rules/arm_rules.h"

bool code::arm_pieces_moves ( machine_op op ) {

	return op == machine_op::ARM_LOAD || op == machine_op::ARM_STORE;

}

bool code::arm_pieces_can_remake ( const machine_instruction& one ) {

	if ( one.op == machine_op::ARM_ADDRESS )
		return ( one.b.reg < 0 || one.b.reg == ARM_SP ) && one.b.index < 0;

	return one.op == machine_op::ARM_NUMBER || one.op == machine_op::ARM_REAL;

}

bool code::arm_pieces_fold ( const register_state& s, const register_plan& plan, machine_instruction& one ) {

	if ( !accesses_is_copy ( one ) )
		return false;

	one = one.b.reg == plan.value + MACHINE_FIRST_VIRTUAL ? arm_pieces_load ( s, plan, one.a.reg, one.place ) : arm_pieces_store ( s, plan, one.b.reg, one.place );

	return true;

}

code::machine_instruction code::arm_pieces_load ( const register_state& s, const register_plan& plan, int32_t to, int32_t place ) {

	machine_instruction made;

	if ( plan.remade ) {

		made = plan.maker;
		made.a.reg = to;

	} else {

		made.op = machine_op::ARM_LOAD;
		made.size = pieces_size ( s, plan );
		made.a = machine_register ( to, made.size );
		made.b = machine_slot_memory ( plan.traits.slot, 0, made.size );

	}

	made.place = place;

	return made;

}

code::machine_instruction code::arm_pieces_store ( const register_state& s, const register_plan& plan, int32_t from, int32_t place ) {

	machine_instruction made;

	made.op = machine_op::ARM_STORE;
	made.size = pieces_size ( s, plan );
	made.a = machine_slot_memory ( plan.traits.slot, 0, made.size );
	made.b = machine_register ( from, made.size );
	made.place = place;

	return made;

}