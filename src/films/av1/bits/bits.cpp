#include "films/av1/bits/bits.h"

void films::av1_bits_open ( av1_bits& from, const uint8_t* bytes, int64_t size, bool still ) {

	from = av1_bits { };
	from.at = bytes;
	from.end = bytes + size;
	from.held = 1;
	from.still = still;
	av1_bits_fill ( from );

}

void films::av1_bits_fill ( av1_bits& from ) {

	while ( from.held <= 56 ) {

		uint64_t next = 0xFF;

		if ( from.at < from.end )
			next = static_cast < uint8_t > ( ~*from.at++ );
		else
			from.beyond++;

		from.value |= next << ( 56 - from.held );
		from.held += 8;

	}

}

bool films::av1_bits_over ( const av1_bits& from ) {

	return from.beyond * 8 - ( from.held - AV1_BITS_LEAST ) > AV1_BITS_LOST;

}

int32_t films::av1_number ( av1_bits& from, int32_t count ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ )
		value = ( value << 1 ) | av1_bit ( from );

	return static_cast < int32_t > ( value );

}

int32_t films::av1_number_below ( av1_bits& from, int32_t most ) {

	int32_t width = 32 - __builtin_clz ( static_cast < uint32_t > ( most ) );
	int32_t spare = ( 1 << width ) - most;
	int32_t value = av1_number ( from, width - 1 );

	return value < spare ? value : ( value << 1 ) - spare + av1_number ( from, 1 );

}

int32_t films::av1_unfold ( int32_t near, int32_t value ) {

	if ( value > 2 * near )
		return value;

	return value & 1 ? near - ( ( value + 1 ) >> 1 ) : near + ( value >> 1 );

}

int32_t films::av1_number_near ( av1_bits& from, int32_t low, int32_t high, int32_t step, int32_t near ) {

	int32_t most = high - low;
	int32_t place = near - low;
	int32_t base = 0;
	int32_t value = 0;

	for ( int32_t i = 0; ; i++ ) {

		int32_t width = i ? step + i - 1 : step;

		if ( most <= base + ( 3 << width ) ) {

			value = av1_number_below ( from, most - base ) + base;
			break;

		}

		if ( !av1_bit ( from ) ) {

			value = av1_number ( from, width ) + base;
			break;

		}

		base += 1 << width;

	}

	return low + ( place * 2 <= most ? av1_unfold ( place, value ) : most - 1 - av1_unfold ( most - 1 - place, value ) );

}