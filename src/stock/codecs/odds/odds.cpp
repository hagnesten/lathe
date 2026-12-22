#include "stock/codecs/odds/odds.h"

void stock::odds_learn ( uint16_t& zero, bool value ) {

	if ( value )
		zero = static_cast < uint16_t > ( zero - ( zero >> ODDS_ADAPT ) );
	else
		zero = static_cast < uint16_t > ( zero + ( ( ODDS_ONE - zero ) >> ODDS_ADAPT ) );

}

void stock::odds_writer::settle ( ) {

	if ( low >> 32 ) {

		int32_t back = bytes.count ( ) - 1;

		while ( bytes [ back ] == 0xFF )
			bytes [ back-- ] = 0;

		bytes [ back ]++;
		low &= 0xFFFFFFFFull;

	}

	while ( range < 0x1000000u ) {

		bytes.push ( static_cast < uint8_t > ( low >> 24 ) );
		low = ( low << 8 ) & 0xFFFFFFFFull;
		range <<= 8;

	}

}

void stock::odds_writer::bit ( uint16_t& zero, bool value ) {

	uint32_t bound = range / ODDS_ONE * zero;

	low += value ? bound : 0;
	range = value ? range - bound : bound;
	odds_learn ( zero, value );
	settle ( );

}

void stock::odds_writer::plain ( uint32_t value, int32_t count ) {

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		range >>= 1;
		low += ( value >> i ) & 1u ? range : 0;
		settle ( );

	}

}

void stock::odds_writer::finish ( ) {

	uint64_t last = low + range - 1;
	int32_t kept = 0;

	while ( ( last & ~( 0xFFFFFFFFull >> kept ) ) < low )
		kept += 8;

	low = last & ~( 0xFFFFFFFFull >> kept );
	range = 0xFFFFFFFFu;
	settle ( );

	for ( int32_t i = 0; i < kept; i += 8 )
		bytes.push ( static_cast < uint8_t > ( low >> ( 24 - i ) ) );

	while ( !bytes.empty ( ) && bytes.back ( ) == 0 )
		bytes.pop ( );

}

stock::odds_reader::odds_reader ( const uint8_t* from, int32_t count ) : bytes ( from ), size ( count ) {

	for ( int32_t i = 0; i < 4; i++ )
		code = ( code << 8 ) | ( at < size ? bytes [ at++ ] : 0u );

}

void stock::odds_reader::settle ( ) {

	while ( range < 0x1000000u ) {

		code = ( code << 8 ) | ( at < size ? bytes [ at++ ] : 0u );
		range <<= 8;

	}

}

bool stock::odds_reader::bit ( uint16_t& zero ) {

	uint32_t bound = range / ODDS_ONE * zero;
	bool value = code >= bound;

	code -= value ? bound : 0;
	range = value ? range - bound : bound;
	odds_learn ( zero, value );
	settle ( );

	return value;

}

uint32_t stock::odds_reader::plain ( int32_t count ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		range >>= 1;

		bool one = code >= range;

		code -= one ? range : 0;
		value = value * 2 + ( one ? 1u : 0u );
		settle ( );

	}

	return value;

}