#include "code/compile/back/x64/x64_pieces/x64_pieces.h"

bool code::x64_pieces_can_remake ( const machine_instruction& one ) {

	switch ( one.op ) {

		case machine_op::MOV: return one.b.kind == machine_kind::IMMEDIATE;
		case machine_op::XOR:
		case machine_op::XORPS: return one.b.kind == machine_kind::REGISTER && one.a.reg == one.b.reg;
		case machine_op::LEA: return ( one.b.reg < 0 || one.b.reg == MACHINE_RSP ) && one.b.index < 0;
		case machine_op::MOVSS:
		case machine_op::MOVSD: return one.steady;
		default: return false;

	}

}

bool code::x64_pieces_reads_memory ( machine_op op ) {

	switch ( op ) {

		case machine_op::MOVZX:
		case machine_op::MOVSX:
		case machine_op::IMUL:
		case machine_op::IMUL3:
		case machine_op::CMOV:
		case machine_op::BSR:
		case machine_op::BSF:
		case machine_op::CMP:
		case machine_op::ADDSS:
		case machine_op::SUBSS:
		case machine_op::MULSS:
		case machine_op::DIVSS:
		case machine_op::SQRTSS:
		case machine_op::ADDSD:
		case machine_op::SUBSD:
		case machine_op::MULSD:
		case machine_op::DIVSD:
		case machine_op::SQRTSD:
		case machine_op::MINSS:
		case machine_op::MAXSS:
		case machine_op::MINSD:
		case machine_op::MAXSD:
		case machine_op::UCOMISS:
		case machine_op::UCOMISD:
		case machine_op::CVTSI2SS:
		case machine_op::CVTSI2SD:
		case machine_op::CVTTSS2SI:
		case machine_op::CVTTSD2SI:
		case machine_op::CVTSS2SD:
		case machine_op::CVTSD2SS: return true;
		default: return x64_pieces_is_sum ( op );

	}

}

bool code::x64_pieces_is_sum ( machine_op op ) {

	return op == machine_op::ADD || op == machine_op::SUB || op == machine_op::AND || op == machine_op::OR || op == machine_op::XOR;

}

bool code::x64_pieces_fold ( const register_state& s, const register_plan& plan, machine_instruction& one, bool reads, bool writes ) {

	int32_t reg = plan.value + MACHINE_FIRST_VIRTUAL;
	bool first = one.a.kind == machine_kind::REGISTER && one.a.reg == reg;
	bool second = one.b.kind == machine_kind::REGISTER && one.b.reg == reg;

	if ( accesses_is_copy ( one ) ) {

		one = second ? x64_pieces_load ( s, plan, one.a.reg, one.place ) : x64_pieces_store ( s, plan, one.b.reg, one.place );

		return true;

	}

	if ( plan.remade )
		return second && !first && one.a.kind == machine_kind::REGISTER && x64_pieces_fold_maker ( plan, one );

	if ( first && second && one.op == machine_op::TEST ) {

		one.op = machine_op::CMP;
		one.a = machine_slot_memory ( plan.traits.slot, 0, one.size );
		one.b = machine_immediate ( 0, one.size );

		return true;

	}

	if ( first == second )
		return false;

	if ( second && one.a.kind == machine_kind::REGISTER && x64_pieces_reads_memory ( one.op ) ) {

		one.b = machine_slot_memory ( plan.traits.slot, 0, one.b.size );

		return true;

	}

	if ( second && one.op == machine_op::LANES && one.target == PAIRING_SECOND && one.condition == PAIRING_SECOND_LANES && one.size == 4 ) {

		one.op = machine_op::MOVSS;
		one.b = machine_slot_memory ( plan.traits.slot, 4, 4 );

		return true;

	}

	if ( first && one.b.kind != machine_kind::MEMORY && ( ( one.op == machine_op::CMP && reads ) || ( x64_pieces_is_sum ( one.op ) && writes ) ) ) {

		one.a = machine_slot_memory ( plan.traits.slot, 0, one.size );

		return true;

	}

	return false;

}

bool code::x64_pieces_fold_maker ( const register_plan& plan, machine_instruction& one ) {

	const machine_instruction& maker = plan.maker;

	if ( maker.steady && x64_pieces_reads_memory ( one.op ) ) {

		one.b = maker.b;

		return true;

	}

	if ( maker.op != machine_op::MOV || !( x64_pieces_is_sum ( one.op ) || one.op == machine_op::CMP ) )
		return false;

	int64_t number = one.size == 8 ? maker.b.value : static_cast < int32_t > ( maker.b.value );

	if ( one.size < 4 || !machine_fits_32 ( number ) )
		return false;

	one.b = machine_immediate ( number, one.size );

	return true;

}

code::machine_op code::x64_pieces_move ( const register_state& s, const register_plan& plan ) {

	uint8_t kind = s.into->classes [ plan.value ];

	return kind == MACHINE_LANES ? machine_op::MOVUPS : kind == MACHINE_SCALAR ? machine_op::MOVSD : machine_op::MOV;

}

code::machine_instruction code::x64_pieces_load ( const register_state& s, const register_plan& plan, int32_t to, int32_t place ) {

	machine_instruction made;

	if ( plan.remade ) {

		made = plan.maker;

		if ( made.op == machine_op::XOR ) {

			made.op = machine_op::MOV;
			made.b = machine_immediate ( 0, 4 );

		} else if ( made.op == machine_op::XORPS ) {

			made.b.reg = to;

		}

		made.a.reg = to;

	} else {

		made.op = x64_pieces_move ( s, plan );
		made.a = machine_register ( to, pieces_size ( s, plan ) );
		made.b = machine_slot_memory ( plan.traits.slot, 0, made.a.size );

	}

	made.place = place;

	return made;

}

code::machine_instruction code::x64_pieces_store ( const register_state& s, const register_plan& plan, int32_t from, int32_t place ) {

	machine_instruction made;

	made.op = x64_pieces_move ( s, plan );
	made.a = machine_slot_memory ( plan.traits.slot, 0, pieces_size ( s, plan ) );
	made.b = machine_register ( from, made.a.size );
	made.place = place;

	return made;

}

bool code::x64_pieces_moves ( machine_op op ) {

	return op == machine_op::MOV || op == machine_op::MOVSD || op == machine_op::MOVUPS;

}