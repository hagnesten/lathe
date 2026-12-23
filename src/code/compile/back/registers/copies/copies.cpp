#include "code/compile/back/registers/copies/copies.h"
#include "stock/essentials/basics/basics.h"

void code::copies_count ( const machine_function& from, stock::list < int32_t >& reads, stock::list < int32_t >& writes ) {

	register_accesses access;

	reads.fill ( from.classes.count ( ), 0 );
	writes.fill ( from.classes.count ( ), 0 );

	for ( const machine_block& block : from.blocks ) {

		for ( const machine_instruction& one : block.code ) {

			accesses_of ( one, access );

			for ( int32_t i = 0; i < access.read_count; i++ )
				if ( machine_is_virtual ( access.reads [ i ] ) )
					reads [ access.reads [ i ] - MACHINE_FIRST_VIRTUAL ]++;

			for ( int32_t i = 0; i < access.write_count; i++ )
				if ( machine_is_virtual ( access.writes [ i ] ) )
					writes [ access.writes [ i ] - MACHINE_FIRST_VIRTUAL ]++;

		}

	}

}

int32_t code::copies_last_read ( const stock::list < machine_instruction >& code, int32_t copy, int32_t reads ) {

	int32_t made = code [ copy ].a.reg;
	int32_t source = code [ copy ].b.reg;
	int32_t end = stock::min ( code.count ( ), copy + COPIES_FARTHEST );
	register_accesses access;

	for ( int32_t i = copy + 1; i < end; i++ ) {

		accesses_of ( code [ i ], access );

		if ( accesses_has ( access.writes, access.write_count, made ) || accesses_has ( access.writes, access.write_count, source ) )
			return -1;

		for ( int32_t k = 0; k < access.read_count; k++ )
			reads -= access.reads [ k ] == made ? 1 : 0;

		if ( reads == 0 )
			return i;

	}

	return -1;

}

void code::copies_run ( machine_function& into ) {

	stock::list < int32_t > reads;
	stock::list < int32_t > writes;

	copies_count ( into, reads, writes );

	for ( machine_block& block : into.blocks ) {

		stock::list < machine_instruction >& code = block.code;
		int32_t kept = 0;

		for ( int32_t i = 0; i < code.count ( ); i++ ) {

			const machine_instruction one = code [ i ];
			int32_t last = -1;

			if ( accesses_is_copy ( one ) && machine_is_virtual ( one.a.reg ) && machine_is_virtual ( one.b.reg ) ) {

				int32_t made = one.a.reg - MACHINE_FIRST_VIRTUAL;

				if ( writes [ made ] == 1 && into.classes [ made ] == into.classes [ one.b.reg - MACHINE_FIRST_VIRTUAL ] )
					last = copies_last_read ( code, i, reads [ made ] );

			}

			for ( int32_t k = i + 1; k <= last; k++ )
				accesses_rename ( code [ k ], one.a.reg, one.b.reg );

			if ( last < 0 )
				code [ kept++ ] = one;

		}

		code.cut ( kept );

	}

}