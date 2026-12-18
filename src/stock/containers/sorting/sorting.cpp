#include "stock/containers/sorting/sorting.h"

bool stock::keys_in_order ( const list < uint64_t >& keys ) {

	for ( int32_t i = 1; i < keys.count ( ); i++ )
		if ( keys [ i ] < keys [ i - 1 ] )
			return false;

	return true;

}

void stock::sort_by_keys ( list < uint64_t >& keys, list < int32_t >& values ) {

	int32_t count = keys.count ( );

	if ( count < 2 || values.count ( ) != count || keys_in_order ( keys ) )
		return;

	list < uint64_t > spare_keys;
	list < int32_t > spare_values;
	list < int32_t > tally;

	spare_keys.resize ( count );
	spare_values.resize ( count );
	tally.resize ( 65536 );

	int32_t* counts = tally.data ( );

	uint64_t* key_from = keys.data ( );
	uint64_t* key_into = spare_keys.data ( );
	int32_t* value_from = values.data ( );
	int32_t* value_into = spare_values.data ( );
	uint64_t differ = 0;

	for ( int32_t i = 1; i < count; i++ )
		differ |= key_from [ i ] ^ key_from [ 0 ];

	for ( int32_t shift = 0; shift < 64; shift += 16 ) {

		if ( ( ( differ >> shift ) & 0xFFFFull ) == 0 )
			continue;

		for ( int32_t d = 0; d < 65536; d++ )
			counts [ d ] = 0;

		for ( int32_t i = 0; i < count; i++ )
			counts [ ( key_from [ i ] >> shift ) & 0xFFFFull ]++;

		int32_t total = 0;

		for ( int32_t d = 0; d < 65536; d++ ) {

			int32_t here = counts [ d ];

			counts [ d ] = total;
			total += here;

		}

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t at = counts [ ( key_from [ i ] >> shift ) & 0xFFFFull ]++;

			key_into [ at ] = key_from [ i ];
			value_into [ at ] = value_from [ i ];

		}

		uint64_t* key_swap = key_from;
		int32_t* value_swap = value_from;

		key_from = key_into;
		key_into = key_swap;
		value_from = value_into;
		value_into = value_swap;

	}

	if ( key_from != keys.data ( ) ) {

		for ( int32_t i = 0; i < count; i++ ) {

			keys [ i ] = key_from [ i ];
			values [ i ] = value_from [ i ];

		}

	}

}