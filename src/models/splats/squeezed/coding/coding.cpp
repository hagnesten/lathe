#include "models/splats/squeezed/coding/coding.h"
#include "stock/essentials/basics/basics.h"

int32_t models::squeezed_moved ( int32_t value, int32_t by ) {

	return static_cast < int32_t > ( static_cast < uint32_t > ( value ) + static_cast < uint32_t > ( by ) );

}

void models::squeezed_model::make ( int32_t amount ) {

	int32_t wide = 3;

	symbols = amount;
	counts.clear ( );
	counts.fill ( amount, 1 );
	starts.resize ( amount );
	table.clear ( );
	shift = 0;

	if ( amount > SQUEEZED_PLAIN_MOST ) {

		while ( amount > 1 << ( wide + 2 ) )
			wide++;

		shift = SQUEEZED_BITS - wide;
		table.fill ( ( 1 << wide ) + 2, 0 );

	}

	total = 0;
	cycle = static_cast < uint32_t > ( amount );
	settle ( );
	cycle = static_cast < uint32_t > ( amount + 6 ) >> 1;
	left = cycle;

}

void models::squeezed_model::settle ( ) {

	total += cycle;

	if ( total > 1u << SQUEEZED_BITS ) {

		total = 0;

		for ( uint16_t& count : counts ) {

			count = static_cast < uint16_t > ( ( count + 1 ) >> 1 );
			total += count;

		}

	}

	uint32_t scale = 0x80000000u / total;
	uint32_t sum = 0;
	int32_t filled = 0;

	for ( int32_t i = 0; i < symbols; i++ ) {

		starts [ i ] = static_cast < uint16_t > ( ( scale * sum ) >> ( 31 - SQUEEZED_BITS ) );
		sum += counts [ i ];

		for ( int32_t up = starts [ i ] >> shift; !table.empty ( ) && filled < up; )
			table [ ++filled ] = static_cast < uint16_t > ( i - 1 );

	}

	while ( filled + 1 < table.count ( ) )
		table [ ++filled ] = static_cast < uint16_t > ( symbols - 1 );

	cycle = stock::min ( ( 5 * cycle ) >> 2, static_cast < uint32_t > ( symbols + 6 ) << 3 );
	left = cycle;

}

void models::squeezed_bit::settle ( ) {

	total += cycle;

	if ( total > 1u << SQUEEZED_BIT_BITS ) {

		total = ( total + 1 ) >> 1;
		zeros = ( zeros + 1 ) >> 1;
		total += zeros == total ? 1 : 0;

	}

	chance = ( zeros * ( 0x80000000u / total ) ) >> ( 31 - SQUEEZED_BIT_BITS );
	cycle = stock::min < uint32_t > ( ( 5 * cycle ) >> 2, SQUEEZED_BIT_CYCLE );
	left = cycle;

}

void models::squeezed_stream::start ( const uint8_t* from, const uint8_t* to ) {

	at = from;
	end = to;
	value = 0;
	span = 0xFFFFFFFFu;
	cut = to - from < 4;

	for ( int32_t i = 0; i < 4 && !cut; i++ )
		value = value << 8 | *at++;

}

void models::squeezed_stream::refill ( ) {

	span = stock::max ( span, 1u );

	while ( span < SQUEEZED_SHORT ) {

		cut = cut || at >= end;
		value = value << 8 | ( cut ? 0u : *at++ );
		span <<= 8;

	}

}

bool models::squeezed_stream::flip ( squeezed_bit& by ) {

	uint32_t low = by.chance * ( span >> SQUEEZED_BIT_BITS );
	bool up = value >= low;

	if ( up ) {

		value -= low;
		span -= low;

	} else {

		span = low;
		by.zeros++;

	}

	if ( span < SQUEEZED_SHORT )
		refill ( );

	if ( --by.left == 0 )
		by.settle ( );

	return up;

}

int32_t models::squeezed_stream::symbol ( squeezed_model& by, int32_t symbols ) {

	if ( by.symbols == 0 )
		by.make ( symbols );

	uint32_t unit = span >> SQUEEZED_BITS;
	uint32_t seen = stock::min ( value / unit, ( 1u << SQUEEZED_BITS ) - 1 );
	int32_t found = 0;
	int32_t past = by.symbols;

	if ( !by.table.empty ( ) ) {

		found = by.table [ static_cast < int32_t > ( seen >> by.shift ) ];
		past = by.table [ static_cast < int32_t > ( seen >> by.shift ) + 1 ] + 1;

	}

	while ( past > found + 1 ) {

		int32_t middle = ( found + past ) >> 1;

		if ( by.starts [ middle ] > seen )
			past = middle;
		else
			found = middle;

	}

	uint32_t low = by.starts [ found ] * unit;

	span = ( found + 1 < by.symbols ? by.starts [ found + 1 ] * unit : span ) - low;
	value -= low;

	if ( span < SQUEEZED_SHORT )
		refill ( );

	by.counts [ found ]++;

	if ( --by.left == 0 )
		by.settle ( );

	return found;

}

uint32_t models::squeezed_stream::bits ( int32_t amount ) {

	if ( amount > 19 ) {

		uint32_t low = bits ( 16 );

		return bits ( amount - 16 ) << 16 | low;

	}

	span >>= amount;

	uint32_t made = stock::min ( value / span, ( 1u << amount ) - 1 );

	value -= span * made;

	if ( span < SQUEEZED_SHORT )
		refill ( );

	return made;

}

void models::squeezed_number::start ( int32_t wide, int32_t contexts ) {

	bits = wide;
	size = 0;
	even = squeezed_bit ( );
	sizes.clear ( );
	sizes.resize ( contexts );
	tails.clear ( );
	tails.resize ( wide );

}

int32_t models::squeezed_number::next ( squeezed_stream& from, int32_t guess, int32_t context ) {

	uint32_t step = 0x80000000u;

	size = from.symbol ( sizes [ context ], bits + 1 );

	if ( size == 0 ) {

		step = from.flip ( even ) ? 1 : 0;

	} else if ( size < 32 ) {

		int32_t top = stock::min ( size, SQUEEZED_TAIL_BITS );

		step = static_cast < uint32_t > ( from.symbol ( tails [ size - 1 ], 1 << top ) );

		if ( size > top )
			step = step << ( size - top ) | from.bits ( size - top );

		step = step >= 1u << ( size - 1 ) ? step + 1 : step - ( ( 1u << size ) - 1 );

	}

	int32_t made = squeezed_moved ( guess, static_cast < int32_t > ( step ) );

	if ( bits < 32 )
		made = made < 0 ? made + ( 1 << bits ) : made >= 1 << bits ? made - ( 1 << bits ) : made;

	return made;

}

void models::squeezed_recent::add ( int32_t value ) {

	int32_t at = high ? SQUEEZED_RECENT - 1 : 0;
	int32_t way = high ? -1 : 1;
	bool outer = high ? value >= values [ 2 ] : value <= values [ 2 ];

	while ( at + way >= 0 && at + way < SQUEEZED_RECENT && ( high ? value < values [ at + way ] : value > values [ at + way ] ) ) {

		values [ at ] = values [ at + way ];
		at += way;

	}

	values [ at ] = value;
	high = outer ? !high : high;

}

int32_t models::squeezed_recent::middle ( ) const {

	return values [ 2 ];

}