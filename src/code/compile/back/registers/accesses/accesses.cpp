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

	uint16_t roles = machine_traits [ static_cast < int32_t > ( one.op ) ].roles;
	bool given = one.a.kind == machine_kind::REGISTER;

	out.read_count = 0;
	out.write_count = 0;

	if ( one.op == machine_op::LANES && ( one.target & IR_LANES_BOTH ) )
		roles |= MACHINE_TAKES_A;

	if ( ( roles & MACHINE_CLEARS ) && given && one.b.kind == machine_kind::REGISTER && one.a.reg == one.b.reg )
		roles = MACHINE_GIVES_A;

	if ( ( roles & MACHINE_TAKES_B ) && ( one.b.kind == machine_kind::REGISTER || one.b.kind == machine_kind::MEMORY ) ) {

		accesses_read ( out, one.b.reg );
		accesses_read ( out, one.b.index );

	}

	if ( given ) {

		if ( roles & MACHINE_TAKES_A )
			accesses_read ( out, one.a.reg );

		if ( roles & ( MACHINE_TAKES_A | MACHINE_GIVES_A ) )
			accesses_read ( out, one.a.index );

		if ( roles & MACHINE_GIVES_A )
			accesses_write ( out, one.a.reg );

	} else if ( one.a.kind == machine_kind::MEMORY && roles != 0 ) {

		accesses_read ( out, one.a.reg );
		accesses_read ( out, one.a.index );

	}

	for ( uint64_t left = one.reads | one.clobbers; left != 0; left &= left - 1 ) {

		int32_t reg = stock::trailing_zeros ( left );

		if ( one.reads & ( 1ull << reg ) )
			accesses_read ( out, reg );

		if ( one.clobbers & ( 1ull << reg ) )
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