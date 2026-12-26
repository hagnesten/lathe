#include "code/compile/back/guards/guards.h"

int32_t code::guards_offset ( const assembled_function& from, int32_t pad ) {

	for ( int32_t i = 0; i < from.landing.count ( ); i += 3 )
		if ( from.landing [ i + 2 ] == pad )
			return from.landing [ i + 1 ];

	return 0;

}

void code::guards_write ( const ir_function& from, assembled_function& out ) {

	assemble_name_handler ( from, out );
	assemble_push32 ( out.unwind, static_cast < uint32_t > ( out.exception_offset ) );
	assemble_push32 ( out.unwind, static_cast < uint32_t > ( out.outgoing ) );

	if ( out.above > 0 )
		assemble_push32 ( out.unwind, static_cast < uint32_t > ( out.above ) );

	int32_t counted = out.unwind.count ( );
	int32_t count = 0;

	assemble_push32 ( out.unwind, 0 );

	for ( int32_t i = from.guards.count ( ) - 1; i >= 0; i-- ) {

		for ( const encoded_guard& one : out.guards ) {

			int32_t around = one.guard;

			while ( around > i )
				around = from.guards [ around ].parent;

			if ( around != i )
				continue;

			assemble_push32 ( out.unwind, static_cast < uint32_t > ( one.start ) );
			assemble_push32 ( out.unwind, static_cast < uint32_t > ( one.end ) );
			assemble_push32 ( out.unwind, static_cast < uint32_t > ( i ) );
			assemble_push32 ( out.unwind, static_cast < uint32_t > ( guards_offset ( out, from.guards [ i ].filter ) ) );
			assemble_push32 ( out.unwind, static_cast < uint32_t > ( guards_offset ( out, from.guards [ i ].body ) ) );
			count++;

		}

	}

	for ( int32_t k = 0; k < 4; k++ )
		out.unwind [ counted + k ] = static_cast < uint8_t > ( count >> ( k * 8 ) );

}