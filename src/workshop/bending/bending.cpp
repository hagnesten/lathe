#include "workshop/bending/bending.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

stock::text workshop::bending_values ( const world::curve& from ) {

	stock::writer out;

	out.natural ( static_cast < uint64_t > ( world::curve_count ( from ) ) );

	for ( int32_t i = 0; i < TYPES_CURVE_KEYS; i++ )
		out.letter ( ' ' ).real ( stock::round ( static_cast < double > ( from.at [ i ] ) * 10000.0 ) / 10000.0 );

	for ( int32_t i = 0; i < TYPES_CURVE_KEYS; i++ )
		out.letter ( ' ' ).real ( stock::round ( static_cast < double > ( from.level [ i ] ) * 10000.0 ) / 10000.0 );

	return out.take ( );

}

void workshop::bending_start ( world::curve& into ) {

	into = world::curve ( );
	into.keys = 2;
	into.level [ 0 ] = 1.0f;
	into.at [ 1 ] = 1.0f;

}

int32_t workshop::bending_add ( world::curve& into, float at, float level ) {

	int32_t count = world::curve_count ( into );

	if ( count >= TYPES_CURVE_KEYS )
		return -1;

	into.at [ count ] = stock::saturate ( at );
	into.level [ count ] = level;
	into.keys = static_cast < uint32_t > ( count + 1 );

	return count;

}

void workshop::bending_remove ( world::curve& into, int32_t index ) {

	int32_t count = world::curve_count ( into );

	if ( index < 0 || index >= count )
		return;

	for ( int32_t i = index; i + 1 < count; i++ ) {

		into.at [ i ] = into.at [ i + 1 ];
		into.level [ i ] = into.level [ i + 1 ];

	}

	into.at [ count - 1 ] = 0.0f;
	into.level [ count - 1 ] = 0.0f;
	into.keys = static_cast < uint32_t > ( count - 1 );

}

float workshop::bending_top ( const world::curve& from ) {

	float top = 1.0f;

	for ( int32_t i = 0; i < world::curve_count ( from ); i++ )
		top = stock::max ( top, from.level [ i ] );

	return top;

}

float workshop::bending_bottom ( const world::curve& from ) {

	float bottom = 0.0f;

	for ( int32_t i = 0; i < world::curve_count ( from ); i++ )
		bottom = stock::min ( bottom, from.level [ i ] );

	return bottom;

}

float workshop::bending_round ( float value ) {

	return static_cast < float > ( stock::round ( static_cast < double > ( value ) * 1000.0 ) / 1000.0 );

}