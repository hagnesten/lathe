#include "world/ramps/ramps.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

static_assert ( sizeof ( world::ramp ) == sizeof ( lathe::gradient ) && __builtin_offsetof ( world::ramp, at ) == __builtin_offsetof ( lathe::gradient, at ) && __builtin_offsetof ( world::ramp, colors ) == __builtin_offsetof ( lathe::gradient, colors ), "a ramp is laid out like the SDK's gradient" );

void world::ramp_read ( const uint8_t* bytes, ramp& out ) {

	stock::bytes_copy ( &out, bytes, sizeof ( ramp ) );

}

void world::ramp_write ( const ramp& from, uint8_t* bytes ) {

	stock::bytes_copy ( bytes, &from, sizeof ( ramp ) );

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