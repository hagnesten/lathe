#include "films/avc/bits/bits.h"
#include "stock/memory/bytes/bytes.h"

bool films::avc_unit_open ( avc_bits& to, const uint8_t* bytes, int64_t size, stock::list < uint8_t >& room ) {

	int64_t made = 0;
	int32_t zeros = 0;

	to = avc_bits { };

	if ( size < 1 || size > LATHE_INT32_MOST - AVC_BITS_SPARE )
		return false;

	room.resize ( static_cast < int32_t > ( size ) + AVC_BITS_SPARE );

	uint8_t* out = room.data ( );

	for ( int64_t i = 0; i < size; i++ ) {

		if ( zeros >= 2 && bytes [ i ] == 3 ) {

			zeros = 0;
			continue;

		}

		zeros = bytes [ i ] == 0 ? zeros + 1 : 0;
		out [ made++ ] = bytes [ i ];

	}

	while ( made > 0 && out [ made - 1 ] == 0 )
		made--;

	stock::bytes_zero ( out + made, AVC_BITS_SPARE );

	if ( made == 0 )
		return false;

	to.bytes = out;
	to.size = made;
	to.end = made * 8 - 1 - __builtin_ctz ( out [ made - 1 ] );

	return true;

}

uint32_t films::avc_look ( const avc_bits& from, int32_t count ) {

	if ( count <= 0 || from.at >= from.size * 8 )
		return 0;

	const uint8_t* at = from.bytes + ( from.at >> 3 );
	uint64_t value = 0;

	for ( int32_t i = 0; i < 5; i++ )
		value = ( value << 8 ) | at [ i ];

	return static_cast < uint32_t > ( ( value >> ( 40 - ( from.at & 7 ) - count ) ) & ( ( 1ull << count ) - 1 ) );

}

void films::avc_skip ( avc_bits& from, int32_t count ) {

	from.at += count;

	if ( from.at > from.size * 8 )
		from.over = true;

}

uint32_t films::avc_take ( avc_bits& from, int32_t count ) {

	uint32_t value = avc_look ( from, count );

	avc_skip ( from, count );

	return value;

}

bool films::avc_flag ( avc_bits& from ) {

	return avc_take ( from, 1 ) != 0;

}

uint32_t films::avc_long ( avc_bits& from ) {

	uint32_t ahead = avc_look ( from, 32 );

	if ( ahead == 0 ) {

		from.over = true;
		return 0;

	}

	int32_t zeros = __builtin_clz ( ahead );

	avc_skip ( from, zeros + 1 );

	return ( 1u << zeros ) - 1 + avc_take ( from, zeros );

}

int32_t films::avc_number ( avc_bits& from ) {

	uint32_t value = avc_long ( from );

	return value > LATHE_INT32_MOST ? LATHE_INT32_MOST : static_cast < int32_t > ( value );

}

int32_t films::avc_signed ( avc_bits& from ) {

	uint32_t value = avc_long ( from );
	int32_t half = static_cast < int32_t > ( value >> 1 );

	return value & 1 ? half + 1 : -half;

}

bool films::avc_more ( const avc_bits& from ) {

	return from.at < from.end;

}

void films::avc_even ( avc_bits& from ) {

	from.at = ( from.at + 7 ) & ~static_cast < int64_t > ( 7 );

}