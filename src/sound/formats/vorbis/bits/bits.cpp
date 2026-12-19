#include "sound/formats/vorbis/bits/bits.h"
#include "stock/math/exponential/exponential.h"

sound::vorbis_bits sound::vorbis_bits_over ( const uint8_t* bytes, int64_t size ) {

	vorbis_bits made;

	made.bytes = bytes;
	made.size = bytes ? size : 0;

	return made;

}

int32_t sound::vorbis_bit ( vorbis_bits& from ) {

	if ( from.at >= from.size ) {

		from.ended = true;

		return 0;

	}

	int32_t value = ( from.bytes [ from.at ] >> from.bit ) & 1;

	if ( ++from.bit == 8 ) {

		from.bit = 0;
		from.at++;

	}

	return value;

}

uint32_t sound::vorbis_read ( vorbis_bits& from, int32_t count ) {

	uint32_t value = 0;
	int32_t got = 0;

	if ( count <= 0 || count > 32 )
		return 0;

	while ( got < count ) {

		if ( from.at >= from.size ) {

			from.ended = true;

			return 0;

		}

		int32_t room = 8 - from.bit;
		int32_t take = count - got < room ? count - got : room;
		uint32_t part = ( static_cast < uint32_t > ( from.bytes [ from.at ] ) >> from.bit ) & ( ( 1u << take ) - 1u );

		value |= part << got;
		got += take;
		from.bit += take;

		if ( from.bit == 8 ) {

			from.bit = 0;
			from.at++;

		}

	}

	return value;

}

int32_t sound::vorbis_ilog ( uint32_t value ) {

	int32_t bits = 0;

	while ( value ) {

		bits++;
		value >>= 1;

	}

	return bits;

}

float sound::vorbis_float ( uint32_t packed ) {

	double mantissa = static_cast < double > ( packed & 0x1FFFFFu );
	int32_t exponent = static_cast < int32_t > ( ( packed & 0x7FE00000u ) >> 21 );

	if ( packed & 0x80000000u )
		mantissa = -mantissa;

	return static_cast < float > ( mantissa * stock::exp2 ( static_cast < double > ( exponent - 788 ) ) );

}

bool sound::vorbis_word ( vorbis_bits& from, const char* letters, int32_t count ) {

	bool same = true;

	for ( int32_t i = 0; i < count; i++ )
		same = vorbis_read ( from, 8 ) == static_cast < uint8_t > ( letters [ i ] ) && same;

	return same && !from.ended;

}