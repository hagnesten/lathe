#include "films/bitwise/bitwise.h"

uint32_t films::flat_take ( flat_bits& from, int32_t count ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t bit = 0;

		if ( ( from.at >> 3 ) < from.size )
			bit = ( from.bytes [ from.at >> 3 ] >> ( 7 - ( from.at & 7 ) ) ) & 1u;
		else
			from.over = true;

		value = ( value << 1 ) | bit;
		from.at++;

	}

	return value;

}

bool films::flat_flag ( flat_bits& from ) {

	return flat_take ( from, 1 ) != 0;

}

int32_t films::flat_number ( flat_bits& from, int32_t count ) {

	return static_cast < int32_t > ( flat_take ( from, count ) );

}

int32_t films::flat_signed ( flat_bits& from, int32_t count ) {

	int32_t value = flat_number ( from, count );

	return flat_flag ( from ) ? -value : value;

}

int32_t films::flat_folded ( flat_bits& from, int32_t count ) {

	int32_t value = flat_number ( from, count );
	int32_t half = 1 << ( count - 1 );

	return value & half ? value - 2 * half : value;

}

int32_t films::flat_below ( flat_bits& from, int32_t most ) {

	int32_t width = 32 - __builtin_clz ( static_cast < uint32_t > ( most ) );
	int32_t spare = ( 1 << width ) - most;
	int32_t value = flat_number ( from, width - 1 );

	return value < spare ? value : ( value << 1 ) - spare + flat_number ( from, 1 );

}

uint32_t films::flat_long ( flat_bits& from ) {

	int32_t zeros = 0;

	while ( !flat_flag ( from ) && zeros < 32 )
		zeros++;

	return zeros >= 32 ? 0xFFFFFFFFu : flat_take ( from, zeros ) + ( 1u << zeros ) - 1;

}

void films::flat_even ( flat_bits& from ) {

	from.at = ( from.at + 7 ) & ~static_cast < int64_t > ( 7 );

}