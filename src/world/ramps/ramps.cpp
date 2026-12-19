#include "world/ramps/ramps.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void world::ramp_read ( const uint8_t* bytes, ramp& out ) {

	stock::bytes_copy ( &out.keys, bytes, 4 );
	stock::bytes_copy ( out.at, bytes + 4, TYPES_GRADIENT_KEYS * 4 );
	stock::bytes_copy ( out.colors, bytes + TYPES_GRADIENT_COLORS, TYPES_GRADIENT_KEYS * 16 );

}

void world::ramp_write ( const ramp& from, uint8_t* bytes ) {

	stock::bytes_copy ( bytes, &from.keys, 4 );
	stock::bytes_copy ( bytes + 4, from.at, TYPES_GRADIENT_KEYS * 4 );
	stock::bytes_copy ( bytes + TYPES_GRADIENT_COLORS, from.colors, TYPES_GRADIENT_KEYS * 16 );

}

int32_t world::ramp_count ( const ramp& from ) {

	return from.keys > TYPES_GRADIENT_KEYS ? TYPES_GRADIENT_KEYS : static_cast < int32_t > ( from.keys );

}

void world::ramp_sample ( const ramp& from, float at, float* rgba ) {

	int32_t count = ramp_count ( from );
	int32_t below = -1;
	int32_t above = -1;

	for ( int32_t i = 0; i < 4; i++ )
		rgba [ i ] = 1.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( from.at [ i ] <= at && ( below < 0 || from.at [ i ] >= from.at [ below ] ) )
			below = i;

		if ( from.at [ i ] >= at && ( above < 0 || from.at [ i ] < from.at [ above ] ) )
			above = i;

	}

	if ( below < 0 )
		below = above;

	if ( above < 0 )
		above = below;

	if ( below < 0 )
		return;

	float span = from.at [ above ] - from.at [ below ];
	float share = span > 0.0f ? stock::clamp ( ( at - from.at [ below ] ) / span, 0.0f, 1.0f ) : 0.0f;

	for ( int32_t i = 0; i < 4; i++ )
		rgba [ i ] = from.colors [ below ] [ i ] + ( from.colors [ above ] [ i ] - from.colors [ below ] [ i ] ) * share;

}