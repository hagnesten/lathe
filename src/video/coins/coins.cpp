#include "video/coins/coins.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

void video::coin_writer::put ( bool set, int32_t odds ) {

	uint32_t split = 1 + ( ( range - 1 ) * static_cast < uint32_t > ( odds ) >> 8 );

	if ( set )
		bottom += split;

	range = set ? range - split : split;

	int32_t shift = stock::leading_zeros ( range ) - 56;

	range <<= shift;
	bottom <<= shift;
	held += shift;

	if ( held >= 40 )
		pass ( held / 8 );

}

void video::coin_writer::number ( uint32_t value, int32_t count ) {

	for ( int32_t i = count - 1; i >= 0; i-- )
		put ( ( value >> i & 1 ) != 0, 128 );

}

void video::coin_writer::pass ( int32_t count ) {

	int32_t left = held + 8 - count * 8;
	uint64_t top = bottom >> left;

	if ( ( top >> count * 8 & 1 ) != 0 ) {

		int32_t last = bytes.count ( ) - 1;

		while ( last >= 0 && bytes [ last ] == 255 )
			bytes [ last-- ] = 0;

		if ( last >= 0 )
			bytes [ last ]++;

	}

	for ( int32_t i = count - 1; i >= 0; i-- )
		bytes.push ( static_cast < uint8_t > ( top >> i * 8 ) );

	bottom &= ( 1ull << left ) - 1;
	held -= count * 8;

}

void video::coin_writer::finish ( ) {

	int32_t shift = ( 8 - held % 8 ) % 8;

	bottom <<= shift;
	held += shift;
	pass ( held / 8 + 1 );

}

void video::coin_costs::begin ( ) {

	for ( int32_t i = 1; i < COINS_COSTS; i++ )
		of [ i ] = stock::round_to_int32 ( ( 8.0f - stock::log2 ( static_cast < float > ( i ) ) ) * 256.0f );

	of [ 0 ] = of [ 1 ];

}

int32_t video::coin_costs::put ( bool set, int32_t odds ) const {

	return of [ set ? 256 - stock::max ( odds, 1 ) : odds ];

}

uint8_t video::coins_odds ( int64_t clear, int64_t set ) {

	int64_t all = clear + set;

	return all > 0 ? static_cast < uint8_t > ( stock::clamp ( ( clear * 256 + all / 2 ) / all, static_cast < int64_t > ( 1 ), static_cast < int64_t > ( 255 ) ) ) : 128;

}