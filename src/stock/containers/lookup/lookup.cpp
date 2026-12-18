#include "stock/containers/lookup/lookup.h"
#include "stock/essentials/basics/basics.h"

uint64_t stock::lookup_mix ( uint64_t key ) {

	key ^= key >> 33;
	key *= 0xFF51AFD7ED558CCDull;
	key ^= key >> 33;
	key *= 0xC4CEB9FE1A85EC53ull;

	return key ^ ( key >> 33 );

}

int32_t stock::lookup_find ( const lookup& table, uint64_t key ) {

	int32_t size = table.keys.count ( );

	if ( size == 0 )
		return -1;

	int32_t mask = size - 1;

	for ( int32_t at = static_cast < int32_t > ( lookup_mix ( key ) & static_cast < uint64_t > ( mask ) ); ; at = ( at + 1 ) & mask ) {

		if ( table.values [ at ] < 0 )
			return -1;

		if ( table.keys [ at ] == key )
			return table.values [ at ];

	}

}

void stock::lookup_grow ( lookup& table ) {

	list < uint64_t > keys = move ( table.keys );
	list < int32_t > values = move ( table.values );
	int32_t size = keys.count ( ) > 0 ? keys.count ( ) * 2 : LOOKUP_FIRST_SLOTS;

	table.keys.fill ( size, 0 );
	table.values.fill ( size, -1 );
	table.used = 0;

	for ( int32_t i = 0; i < keys.count ( ); i++ )
		if ( values [ i ] >= 0 )
			lookup_set ( table, keys [ i ], values [ i ] );

}

void stock::lookup_set ( lookup& table, uint64_t key, int32_t value ) {

	if ( ( table.used + 1 ) * 2 > table.keys.count ( ) )
		lookup_grow ( table );

	int32_t mask = table.keys.count ( ) - 1;

	for ( int32_t at = static_cast < int32_t > ( lookup_mix ( key ) & static_cast < uint64_t > ( mask ) ); ; at = ( at + 1 ) & mask ) {

		if ( table.values [ at ] < 0 ) {

			table.keys [ at ] = key;
			table.values [ at ] = value;
			table.used++;

			return;

		}

		if ( table.keys [ at ] == key ) {

			table.values [ at ] = value;

			return;

		}

	}

}

void stock::lookup_clear ( lookup& table ) {

	table.keys.clear ( );
	table.values.clear ( );
	table.used = 0;

}