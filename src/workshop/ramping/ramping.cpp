#include "workshop/ramping/ramping.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

stock::text workshop::ramping_values ( const world::ramp& from ) {

	stock::writer out;

	out.natural ( static_cast < uint64_t > ( world::ramp_count ( from ) ) );

	for ( int32_t i = 0; i < TYPES_GRADIENT_KEYS; i++ )
		out.letter ( ' ' ).real ( stock::round ( static_cast < double > ( from.at [ i ] ) * 10000.0 ) / 10000.0 );

	for ( int32_t i = 0; i < TYPES_GRADIENT_KEYS; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			out.letter ( ' ' ).real ( stock::round ( static_cast < double > ( from.colors [ i ] [ c ] ) * 10000.0 ) / 10000.0 );

	return stock::text ( out.get ( ), out.size ( ) );

}

void workshop::ramping_start ( world::ramp& into ) {

	into = world::ramp ( );
	into.keys = 2;
	into.at [ 1 ] = 1.0f;

	for ( int32_t i = 0; i < 2; i++ )
		for ( int32_t c = 0; c < 4; c++ )
			into.colors [ i ] [ c ] = 1.0f;

}

int32_t workshop::ramping_add ( world::ramp& into, float at ) {

	int32_t count = world::ramp_count ( into );

	if ( count >= TYPES_GRADIENT_KEYS )
		return -1;

	float color [ 4 ] = { };

	world::ramp_sample ( into, at, color );
	into.at [ count ] = stock::clamp ( at, 0.0f, 1.0f );

	for ( int32_t c = 0; c < 4; c++ )
		into.colors [ count ] [ c ] = color [ c ];

	into.keys = static_cast < uint32_t > ( count + 1 );

	return count;

}

void workshop::ramping_remove ( world::ramp& into, int32_t index ) {

	int32_t count = world::ramp_count ( into );

	if ( index < 0 || index >= count )
		return;

	for ( int32_t i = index; i + 1 < count; i++ ) {

		into.at [ i ] = into.at [ i + 1 ];

		for ( int32_t c = 0; c < 4; c++ )
			into.colors [ i ] [ c ] = into.colors [ i + 1 ] [ c ];

	}

	into.at [ count - 1 ] = 0.0f;

	for ( int32_t c = 0; c < 4; c++ )
		into.colors [ count - 1 ] [ c ] = 0.0f;

	into.keys = static_cast < uint32_t > ( count - 1 );

}

int32_t workshop::ramping_nearest ( const world::ramp& from, float at, float reach ) {

	int32_t best = -1;
	float closest = reach;

	for ( int32_t i = 0; i < world::ramp_count ( from ); i++ ) {

		float apart = stock::abs ( from.at [ i ] - at );

		if ( apart <= closest ) {

			best = i;
			closest = apart;

		}

	}

	return best;

}