#include "films/avc/chances/chances.h"
#include "stock/essentials/basics/basics.h"

void films::avc_chances_begin ( avc_chances& to, int32_t set, int32_t quant ) {

	int32_t strength = stock::clamp ( quant, 0, 51 );

	for ( int32_t i = 0; i < AVC_CHANCES; i++ ) {

		int32_t slope = avc_starts [ set ] [ i ] [ 0 ];
		int32_t start = avc_starts [ set ] [ i ] [ 1 ];
		int32_t made = stock::clamp ( ( ( slope * strength ) >> 4 ) + start, 1, 126 );

		to.states [ i ] = static_cast < uint8_t > ( made <= 63 ? ( 63 - made ) << 1 : ( ( made - 64 ) << 1 ) | 1 );

	}

}

void films::avc_chances_open ( avc_chances& to, const avc_bits& from ) {

	to.bytes = from.bytes;
	to.size = from.size;
	to.at = ( from.at + 7 ) >> 3;
	to.value = 0;
	to.held = 0;
	to.range = 510;
	avc_chances_fill ( to );
	to.over = to.over || ( to.value >> 55 ) >= to.range;

}

void films::avc_chances_fill ( avc_chances& from ) {

	while ( from.held <= 56 ) {

		if ( from.at < from.size )
			from.value |= static_cast < uint64_t > ( from.bytes [ from.at ] ) << ( 56 - from.held );
		else if ( from.at > from.size + AVC_CHANCE_BEYOND )
			from.over = true;

		from.at++;
		from.held += 8;

	}

}

bool films::avc_chances_last ( avc_chances& from ) {

	if ( from.held < 16 )
		avc_chances_fill ( from );

	from.range -= 2;

	uint64_t edge = static_cast < uint64_t > ( from.range ) << 55;

	if ( from.value >= edge )
		return true;

	if ( from.range < 256 ) {

		from.range <<= 1;
		from.value <<= 1;
		from.held--;

	}

	return false;

}

int64_t films::avc_chances_place ( const avc_chances& from ) {

	return from.at * 8 - from.held + 9;

}