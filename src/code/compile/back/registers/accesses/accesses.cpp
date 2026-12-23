#include "code/compile/back/registers/accesses/accesses.h"
#include "stock/essentials/bits/bits.h"

void code::accesses_read ( register_accesses& out, int32_t reg ) {

	if ( reg >= 0 && out.read_count < ACCESSES_MOST )
		out.reads [ out.read_count++ ] = reg;

}

void code::accesses_write ( register_accesses& out, int32_t reg ) {

	if ( reg >= 0 && out.write_count < ACCESSES_MOST )
		out.writes [ out.write_count++ ] = reg;

}

void code::accesses_of ( const machine_instruction& one, register_accesses& out ) {

	out.read_count = 0;
	out.write_count = 0;

	auto address = [ & ] ( const machine_operand& operand ) {

		if ( operand.kind != machine_kind::MEMORY )
			return;

		accesses_read ( out, operand.reg );
		accesses_read ( out, operand.index );

	};

	auto source = [ & ] ( const machine_operand& operand ) {

		if ( operand.kind == machine_kind::REGISTER )
			accesses_read ( out, operand.reg );
		else
			address ( operand );

	};

	auto target = [ & ] ( const machine_operand& operand, bool also_read ) {

		if ( operand.kind == machine_kind::REGISTER ) {

			if ( also_read )
				accesses_read ( out, operand.reg );

			accesses_write ( out, operand.reg );

		} else {

			address ( operand );

		}

	};

	bool same = one.a.kind == machine_kind::REGISTER && one.b.kind == machine_kind::REGISTER && one.a.reg == one.b.reg;

	switch ( one.op ) {

		case machine_op::MOV:
		case machine_op::MOVZX:
		case machine_op::MOVSX:
		case machine_op::LEA:
		case machine_op::COPY:
		case machine_op::MOVSS:
		case machine_op::MOVSD:
		case machine_op::MOVAPS:
		case machine_op::MOVUPS:
		case machine_op::CVTSI2SS:
		case machine_op::CVTSI2SD:
		case machine_op::CVTTSS2SI:
		case machine_op::CVTTSD2SI:
		case machine_op::CVTSS2SD:
		case machine_op::CVTSD2SS:
		case machine_op::SQRTSS:
		case machine_op::SQRTSD:
		case machine_op::MOVD:
		case machine_op::IMUL3:
		case machine_op::SETCC:
		case machine_op::BSR:
		case machine_op::BSF:

			source ( one.b );
			target ( one.a, false );

			break;

		case machine_op::XOR:
		case machine_op::XORPS:

			if ( same ) {

				accesses_write ( out, one.a.reg );

				break;

			}

			source ( one.b );
			target ( one.a, true );

			break;

		case machine_op::ADD:
		case machine_op::SUB:
		case machine_op::AND:
		case machine_op::OR:
		case machine_op::IMUL:
		case machine_op::SHL:
		case machine_op::SHR:
		case machine_op::SAR:
		case machine_op::CMOV:
		case machine_op::ADDSS:
		case machine_op::SUBSS:
		case machine_op::MULSS:
		case machine_op::DIVSS:
		case machine_op::ADDSD:
		case machine_op::SUBSD:
		case machine_op::MULSD:
		case machine_op::DIVSD:
		case machine_op::MINSS:
		case machine_op::MAXSS:
		case machine_op::MINSD:
		case machine_op::MAXSD:
		case machine_op::ANDPS:

			source ( one.b );
			target ( one.a, true );

			break;

		case machine_op::LANES:

			source ( one.b );
			target ( one.a, ( one.target & IR_LANES_BOTH ) != 0 );

			break;

		case machine_op::CMP:
		case machine_op::TEST:
		case machine_op::UCOMISS:
		case machine_op::UCOMISD:
		case machine_op::CMPXCHG:

			source ( one.a );
			source ( one.b );

			break;

		case machine_op::XADD:
		case machine_op::XCHG:

			source ( one.b );
			target ( one.a, true );

			break;

		case machine_op::GS_LOAD:
		case machine_op::FS_LOAD:

			target ( one.a, false );

			break;

		case machine_op::ADD_SECREL:

			target ( one.a, true );

			break;

		case machine_op::NEG:
		case machine_op::NOT:
		case machine_op::BSWAP:

			target ( one.a, true );

			break;

		case machine_op::EXTEND_AX:

			accesses_write ( out, one.a.reg );

			break;

		case machine_op::IDIV:
		case machine_op::DIV:
		case machine_op::MUL_WIDE:
		case machine_op::IMUL_WIDE:
		case machine_op::CALL:

			source ( one.a );

			break;

		default:

			break;

	}

	for ( uint32_t left = one.reads | one.clobbers; left != 0; left &= left - 1 ) {

		int32_t reg = stock::trailing_zeros ( left );

		if ( one.reads & ( 1u << reg ) )
			accesses_read ( out, reg );

		if ( one.clobbers & ( 1u << reg ) )
			accesses_write ( out, reg );

	}

}

bool code::accesses_has ( const int32_t* list, int32_t count, int32_t reg ) {

	for ( int32_t i = 0; i < count; i++ )
		if ( list [ i ] == reg )
			return true;

	return false;

}

void code::accesses_rename ( machine_instruction& one, int32_t from, int32_t to ) {

	int32_t* places [ 4 ] = { &one.a.reg, &one.a.index, &one.b.reg, &one.b.index };

	for ( int32_t* place : places )
		if ( *place == from )
			*place = to;

}

bool code::accesses_is_copy ( const machine_instruction& one ) {

	return one.op == machine_op::COPY && one.a.kind == machine_kind::REGISTER && one.b.kind == machine_kind::REGISTER;

}

void code::accesses_rename_all ( machine_function& into, const stock::list < int32_t >& to ) {

	for ( machine_block& block : into.blocks ) {

		int32_t kept = 0;

		for ( int32_t i = 0; i < block.code.count ( ); i++ ) {

			machine_instruction& one = block.code [ i ];
			int32_t* places [ 4 ] = { &one.a.reg, &one.a.index, &one.b.reg, &one.b.index };

			for ( int32_t* place : places )
				if ( machine_is_virtual ( *place ) )
					*place = to [ *place - MACHINE_FIRST_VIRTUAL ];

			if ( accesses_is_copy ( one ) && one.a.reg == one.b.reg )
				continue;

			if ( kept != i )
				block.code [ kept ] = one;

			kept++;

		}

		block.code.cut ( kept );

	}

}