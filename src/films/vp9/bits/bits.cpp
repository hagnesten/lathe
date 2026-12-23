#include "films/vp9/bits/bits.h"

void films::vp9_bits_fill ( vp9_bits& from ) {

	while ( from.held <= 56 ) {

		if ( from.at < from.end )
			from.value |= static_cast < uint64_t > ( *from.at++ ) << ( 56 - from.held );
		else if ( from.beyond < VP9_BITS_BEYOND )
			from.beyond++;
		else
			from.over = true;

		from.held += 8;

	}

}

bool films::vp9_bits_open ( vp9_bits& from, const uint8_t* bytes, int64_t size ) {

	from = vp9_bits { };

	if ( size < 1 )
		return false;

	from.at = bytes;
	from.end = bytes + size;

	return !vp9_take ( from, 128 );

}

uint32_t films::vp9_take_number ( vp9_bits& from, int32_t count ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ )
		value = ( value << 1 ) | ( vp9_take ( from, 128 ) ? 1u : 0u );

	return value;

}

int32_t films::vp9_take_tree ( vp9_bits& from, const int8_t* tree, const uint8_t* chances ) {

	int32_t at = 0;

	do
		at = tree [ at + ( vp9_take ( from, chances [ at >> 1 ] ) ? 1 : 0 ) ];
	while ( at > 0 );

	return -at;

}