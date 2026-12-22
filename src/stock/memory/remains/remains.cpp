#include "stock/memory/remains/remains.h"

void stock::remains_read ( memory_remains& into ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( memory_tag::COUNT ); i++ )
		into.held [ i ] = memory_used ( static_cast < memory_tag > ( i ) );

}

int64_t stock::remains_blocks ( const memory_remains& from ) {

	int64_t total = 0;

	for ( const memory_use& each : from.held )
		total += each.blocks;

	return total;

}

void stock::remains_write ( const memory_remains& from, writer& into ) {

	int64_t blocks = remains_blocks ( from );
	int64_t bytes = 0;

	for ( const memory_use& each : from.held )
		bytes += each.bytes;

	if ( blocks == 0 ) {

		into.add ( "no memory was left behind\n" );

		return;

	}

	into.number ( blocks ).add ( blocks == 1 ? " memory block was left behind, " : " memory blocks were left behind, " ).bytes ( bytes ).letter ( '\n' );

	for ( int32_t i = 0; i < static_cast < int32_t > ( memory_tag::COUNT ); i++ )
		if ( from.held [ i ].blocks != 0 )
			into.add ( "  " ).add ( memory_tag_name ( static_cast < memory_tag > ( i ) ) ).add ( ": " ).number ( from.held [ i ].blocks ).add ( ", " ).bytes ( from.held [ i ].bytes ).letter ( '\n' );

}