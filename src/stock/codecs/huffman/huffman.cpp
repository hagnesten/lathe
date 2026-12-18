#include "stock/codecs/huffman/huffman.h"
#include "stock/essentials/check/check.h"
#include "stock/essentials/basics/basics.h"

void stock::huffman_lengths ( const int32_t* counts, int32_t symbols, int32_t limit, uint8_t* lengths ) {

	LATHE_CHECK ( symbols >= 0 && symbols <= HUFFMAN_SYMBOLS_MOST && limit >= 1 && limit <= HUFFMAN_LENGTH_MOST && symbols <= ( 1 << limit ) );

	huffman_leaf leaves [ HUFFMAN_SYMBOLS_MOST ];
	int64_t weights [ HUFFMAN_SYMBOLS_MOST ];
	int32_t parents [ HUFFMAN_SYMBOLS_MOST ];
	int32_t depths [ HUFFMAN_SYMBOLS_MOST ];
	int32_t used = 0;

	for ( int32_t i = 0; i < symbols; i++ ) {

		lengths [ i ] = 0;

		if ( counts [ i ] <= 0 )
			continue;

		int32_t at = used++;

		while ( at > 0 && leaves [ at - 1 ].weight > counts [ i ] ) {

			leaves [ at ] = leaves [ at - 1 ];
			at--;

		}

		leaves [ at ].weight = counts [ i ];
		leaves [ at ].symbol = i;

	}

	if ( used == 0 )
		return;

	if ( used == 1 ) {

		lengths [ leaves [ 0 ].symbol ] = 1;

		return;

	}

	int32_t leaf = 0;
	int32_t node = 0;
	int32_t made = 0;

	while ( made < used - 1 ) {

		int64_t weight = 0;

		for ( int32_t pick = 0; pick < 2; pick++ ) {

			if ( leaf < used && ( node >= made || leaves [ leaf ].weight <= weights [ node ] ) ) {

				weight += leaves [ leaf ].weight;
				leaves [ leaf++ ].parent = made;

			} else {

				weight += weights [ node ];
				parents [ node++ ] = made;

			}

		}

		weights [ made++ ] = weight;

	}

	depths [ used - 2 ] = 0;

	for ( int32_t i = used - 3; i >= 0; i-- )
		depths [ i ] = depths [ parents [ i ] ] + 1;

	int64_t full = 1ll << limit;
	int64_t kraft = 0;

	for ( int32_t i = 0; i < used; i++ ) {

		leaves [ i ].length = min ( depths [ leaves [ i ].parent ] + 1, limit );
		kraft += full >> leaves [ i ].length;

	}

	while ( kraft > full ) {

		int32_t at = 0;

		while ( leaves [ at ].length >= limit )
			at++;

		leaves [ at ].length++;
		kraft -= full >> leaves [ at ].length;

	}

	while ( kraft < full ) {

		int32_t at = 0;

		for ( int32_t i = 1; i < used; i++ )
			if ( leaves [ i ].length >= leaves [ at ].length )
				at = i;

		kraft += full >> leaves [ at ].length;
		leaves [ at ].length--;

	}

	for ( int32_t i = 0; i < used; i++ )
		lengths [ leaves [ i ].symbol ] = static_cast < uint8_t > ( leaves [ i ].length );

}

void stock::huffman_codes ( const uint8_t* lengths, int32_t symbols, uint16_t* codes ) {

	int32_t counts [ HUFFMAN_LENGTH_MOST + 2 ] = { };
	uint32_t next [ HUFFMAN_LENGTH_MOST + 2 ] = { };

	for ( int32_t i = 0; i < symbols; i++ )
		counts [ lengths [ i ] ]++;

	counts [ 0 ] = 0;

	for ( int32_t length = 1; length <= HUFFMAN_LENGTH_MOST; length++ )
		next [ length ] = ( next [ length - 1 ] + static_cast < uint32_t > ( counts [ length - 1 ] ) ) << 1;

	for ( int32_t i = 0; i < symbols; i++ )
		codes [ i ] = lengths [ i ] != 0 ? static_cast < uint16_t > ( next [ lengths [ i ] ]++ ) : 0;

}

stock::huffman_shape stock::huffman_shape_of ( const uint8_t* lengths, int32_t symbols ) {

	int64_t full = 1ll << HUFFMAN_LENGTH_MOST;
	int64_t kraft = 0;

	for ( int32_t i = 0; i < symbols; i++ )
		if ( lengths [ i ] != 0 )
			kraft += full >> lengths [ i ];

	return kraft == 0 ? huffman_shape::EMPTY : kraft == full ? huffman_shape::COMPLETE : kraft < full ? huffman_shape::SHORT : huffman_shape::OVER;

}

uint16_t stock::huffman_reverse ( uint16_t code, int32_t length ) {

	uint32_t made = 0;

	for ( int32_t i = 0; i < length; i++ )
		made |= ( ( code >> i ) & 1u ) << ( length - 1 - i );

	return static_cast < uint16_t > ( made );

}