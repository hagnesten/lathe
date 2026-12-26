#include "sound/formats/opus/ranging/ranging.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void sound::opus_range_open ( opus_range& to, const uint8_t* bytes, int32_t size ) {

	to = opus_range ( );
	to.bytes = bytes;
	to.size = size;
	to.total = OPUS_RANGE_START;
	to.span = 128;
	to.rest = opus_range_next ( to );
	to.value = 127 - ( to.rest >> 1 );
	opus_range_fill ( to );

}

void sound::opus_range_write ( opus_range& to, uint8_t* bytes, int32_t size ) {

	to = opus_range ( );
	to.bytes = bytes;
	to.made = bytes;
	to.size = size;
	to.total = OPUS_RANGE_START + 24;
	to.span = OPUS_RANGE_TOP;
	stock::bytes_zero ( bytes, size );

}

void sound::opus_range_emit ( opus_range& to, uint32_t bits ) {

	for ( int32_t i = to.at - 1; bits > 255 && i >= 0; i-- )
		if ( ++to.made [ i ] != 0 )
			break;

	if ( to.at < to.size )
		to.made [ to.at++ ] |= static_cast < uint8_t > ( bits );

}

void sound::opus_range_close ( opus_range& to ) {

	int32_t free = stock::bit_width ( to.span ) - 1;
	uint32_t end = ( to.value + ( 1u << free ) - 1 ) >> free << free;

	if ( end + ( 1u << free ) > to.value + to.span ) {

		free--;
		end = ( to.value + ( 1u << free ) - 1 ) >> free << free;

	}

	while ( end != 0 ) {

		opus_range_emit ( to, end >> 23 );
		end = ( end << 8 ) & ( OPUS_RANGE_TOP - 1 );

	}

	if ( to.held > 0 )
		to.made [ to.size - to.back - 1 ] |= static_cast < uint8_t > ( to.window );

}

uint32_t sound::opus_range_next ( opus_range& from ) {

	return from.at < from.size ? from.bytes [ from.at++ ] : 0;

}

void sound::opus_range_fill ( opus_range& from ) {

	while ( from.span <= OPUS_RANGE_LOW ) {

		uint32_t before = from.rest;

		from.total += 8;
		from.span <<= 8;

		if ( from.made ) {

			opus_range_emit ( from, from.value >> 23 );
			from.value = ( from.value << 8 ) & ( OPUS_RANGE_TOP - 1 );

			continue;

		}

		from.rest = opus_range_next ( from );
		from.value = ( ( from.value << 8 ) + ( 255 & ~( ( before << 8 | from.rest ) >> 1 ) ) ) & ( OPUS_RANGE_TOP - 1 );

	}

}

uint32_t sound::opus_range_find ( opus_range& from, uint32_t count ) {

	from.step = from.span / count;

	return count - stock::min ( from.value / from.step + 1, count );

}

void sound::opus_range_take ( opus_range& from, uint32_t low, uint32_t high, uint32_t count ) {

	if ( from.made )
		from.step = from.span / count;

	uint32_t above = from.step * ( count - high );

	if ( !from.made )
		from.value -= above;
	else if ( low > 0 )
		from.value += from.span - from.step * ( count - low );

	from.span = low > 0 ? from.step * ( high - low ) : from.span - above;
	opus_range_fill ( from );

}

bool sound::opus_range_rare ( opus_range& from, int32_t bits, bool wanted ) {

	uint32_t part = from.span >> bits;
	bool is = from.made ? wanted : from.value < part;

	if ( from.made && is )
		from.value += from.span - part;
	else if ( !from.made && !is )
		from.value -= part;

	from.span = is ? part : from.span - part;
	opus_range_fill ( from );

	return is;

}

int32_t sound::opus_range_pick ( opus_range& from, const uint8_t* odds, int32_t bits, int32_t wanted ) {

	uint32_t step = from.span >> bits;
	uint32_t above = from.span;
	int32_t picked = 0;
	uint32_t below = step * odds [ 0 ];

	while ( from.made ? picked < wanted : from.value < below ) {

		above = below;
		below = step * odds [ ++picked ];

	}

	from.value = from.made ? from.value + from.span - above : from.value - below;
	from.span = above - below;
	opus_range_fill ( from );

	return picked;

}

uint32_t sound::opus_range_even ( opus_range& from, uint32_t count, uint32_t wanted ) {

	int32_t bits = stock::max ( stock::bit_width ( count - 1 ) - OPUS_RANGE_WHOLE, 0 );
	uint32_t parts = ( ( count - 1 ) >> bits ) + 1;
	uint32_t got = from.made ? wanted >> bits : opus_range_find ( from, parts );

	opus_range_take ( from, got, got + 1, parts );

	return bits == 0 ? got : stock::min ( got << bits | opus_range_bits ( from, bits, wanted & ( ( 1u << bits ) - 1 ) ), count - 1 );

}

uint32_t sound::opus_range_bits ( opus_range& from, int32_t bits, uint32_t wanted ) {

	from.total += bits;

	if ( from.made ) {

		from.window |= wanted << from.held;
		from.held += bits;

		for ( ; from.held >= 8; from.held -= 8 ) {

			from.made [ from.size - ++from.back ] = static_cast < uint8_t > ( from.window );
			from.window >>= 8;

		}

		return wanted;

	}

	while ( from.held < bits ) {

		uint32_t next = from.back < from.size ? from.bytes [ from.size - ++from.back ] : 0;

		from.window |= next << from.held;
		from.held += 8;

	}

	uint32_t got = from.window & ( ( 1u << bits ) - 1 );

	from.window >>= bits;
	from.held -= bits;

	return got;

}

int32_t sound::opus_range_steep ( opus_range& from, uint32_t odds, int32_t decay, int32_t wanted ) {

	uint32_t got = from.made ? 0 : opus_range_find ( from, 32768 );
	int32_t far = stock::abs ( wanted );
	uint32_t low = 0;
	int32_t value = 0;

	if ( from.made ? far > 0 : got >= odds ) {

		value = 1;
		low = odds;
		odds = ( ( 32768 - 32 - odds ) * static_cast < uint32_t > ( 16384 - decay ) >> 15 ) + 1;

		while ( odds > 1 && ( from.made ? value < far : got >= low + 2 * odds ) ) {

			odds *= 2;
			low += odds;
			odds = ( ( odds - 2 ) * static_cast < uint32_t > ( decay ) >> 15 ) + 1;
			value++;

		}

		if ( odds <= 1 ) {

			uint32_t more = from.made ? stock::min ( static_cast < uint32_t > ( far - value ), ( 32766 - low ) >> 1 ) : ( got - low ) >> 1;

			value += static_cast < int32_t > ( more );
			low += 2 * more;

		}

		if ( from.made ? wanted < 0 : got < low + odds )
			value = -value;
		else
			low += odds;

	}

	opus_range_take ( from, low, stock::min ( low + odds, 32768u ), 32768 );

	return value;

}

int32_t sound::opus_range_used ( const opus_range& from ) {

	return from.total - stock::bit_width ( from.span );

}

int32_t sound::opus_range_eighths ( const opus_range& from ) {

	int32_t wide = stock::bit_width ( from.span );
	uint32_t top = from.span >> ( wide - 16 );

	for ( int32_t i = 0; i < 3; i++ ) {

		top = top * top >> 15;

		uint32_t half = top >> 16;

		wide = wide << 1 | static_cast < int32_t > ( half );
		top >>= half;

	}

	return ( from.total << 3 ) - wide;

}