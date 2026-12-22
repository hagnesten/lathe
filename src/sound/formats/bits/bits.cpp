#include "sound/formats/bits/bits.h"
#include "stock/essentials/bits/bits.h"
#include "stock/essentials/endian/endian.h"

uint64_t sound::bits_peek ( const bit_reader& from ) {

	int64_t byte = from.at >> 3;
	uint64_t word = 0;

	if ( from.size - byte >= 8 )
		word = stock::read_be64 ( from.bytes + byte );
	else
		for ( int32_t i = 0; i < 8; i++ )
			word = word << 8 | ( byte + i < from.size ? from.bytes [ byte + i ] : 0 );

	return word << ( from.at & 7 );

}

uint32_t sound::bits_take ( bit_reader& from, int32_t count ) {

	uint64_t word = bits_peek ( from );

	from.at += count;

	return count == 0 ? 0 : static_cast < uint32_t > ( word >> ( 64 - count ) );

}

int64_t sound::bits_take_signed ( bit_reader& from, int32_t count ) {

	int64_t word = static_cast < int64_t > ( bits_peek ( from ) );

	from.at += count;

	return count == 0 ? 0 : word >> ( 64 - count );

}

bool sound::bits_zeros ( bit_reader& from, int64_t& out ) {

	out = 0;

	while ( !bits_spent ( from ) && from.at < from.size * 8 ) {

		int32_t zeros = stock::leading_zeros ( bits_peek ( from ) );

		if ( zeros < BITS_PEEKED ) {

			out += zeros;
			from.at += zeros + 1;

			return !bits_spent ( from );

		}

		out += BITS_PEEKED;
		from.at += BITS_PEEKED;

	}

	return false;

}

bool sound::bits_spent ( const bit_reader& from ) {

	return from.at > from.size * 8;

}