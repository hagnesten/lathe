#include "world/curves/curves.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void world::curve_read ( const uint8_t* bytes, curve& out ) {

	stock::bytes_copy ( &out.keys, bytes, 4 );
	stock::bytes_copy ( out.at, bytes + 4, TYPES_CURVE_KEYS * 4 );
	stock::bytes_copy ( out.level, bytes + 4 + TYPES_CURVE_KEYS * 4, TYPES_CURVE_KEYS * 4 );

}

void world::curve_write ( const curve& from, uint8_t* bytes ) {

	stock::bytes_copy ( bytes, &from.keys, 4 );
	stock::bytes_copy ( bytes + 4, from.at, TYPES_CURVE_KEYS * 4 );
	stock::bytes_copy ( bytes + 4 + TYPES_CURVE_KEYS * 4, from.level, TYPES_CURVE_KEYS * 4 );

}

int32_t world::curve_count ( const curve& from ) {

	return from.keys > TYPES_CURVE_KEYS ? TYPES_CURVE_KEYS : static_cast < int32_t > ( from.keys );

}

void world::curve_order ( const curve& from, int32_t* order ) {

	for ( int32_t i = 0; i < curve_count ( from ); i++ ) {

		int32_t j = i;

		for ( ; j > 0 && from.at [ order [ j - 1 ] ] > from.at [ i ]; j-- )
			order [ j ] = order [ j - 1 ];

		order [ j ] = i;

	}

}

float world::curve_slope ( float before, float after, float width_before, float width_after ) {

	if ( before * after <= 0.0f )
		return 0.0f;

	float weight_before = 2.0f * width_after + width_before;
	float weight_after = width_after + 2.0f * width_before;

	return ( weight_before + weight_after ) / ( weight_before / before + weight_after / after );

}

float world::curve_sample ( const curve& from, float at ) {

	int32_t count = curve_count ( from );
	int32_t order [ TYPES_CURVE_KEYS ] = { };

	if ( count == 0 )
		return 1.0f;

	curve_order ( from, order );

	if ( at <= from.at [ order [ 0 ] ] )
		return from.level [ order [ 0 ] ];

	if ( at >= from.at [ order [ count - 1 ] ] )
		return from.level [ order [ count - 1 ] ];

	int32_t k = 0;

	while ( at >= from.at [ order [ k + 1 ] ] )
		k++;

	float widths [ 3 ] = { };
	float rises [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t left = k + i - 1;

		if ( left < 0 || left + 1 >= count )
			continue;

		widths [ i ] = stock::max ( from.at [ order [ left + 1 ] ] - from.at [ order [ left ] ], 1e-6f );
		rises [ i ] = ( from.level [ order [ left + 1 ] ] - from.level [ order [ left ] ] ) / widths [ i ];

	}

	float start = k > 0 ? curve_slope ( rises [ 0 ], rises [ 1 ], widths [ 0 ], widths [ 1 ] ) : rises [ 1 ];
	float end = k + 2 < count ? curve_slope ( rises [ 1 ], rises [ 2 ], widths [ 1 ], widths [ 2 ] ) : rises [ 1 ];
	float low = from.level [ order [ k ] ];
	float high = from.level [ order [ k + 1 ] ];
	float t = ( at - from.at [ order [ k ] ] ) / widths [ 1 ];
	float square = t * t;
	float cube = square * t;

	return ( 2.0f * cube - 3.0f * square + 1.0f ) * low + ( cube - 2.0f * square + t ) * widths [ 1 ] * start + ( 3.0f * square - 2.0f * cube ) * high + ( cube - square ) * widths [ 1 ] * end;

}