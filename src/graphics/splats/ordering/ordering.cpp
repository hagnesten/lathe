#include "graphics/splats/ordering/ordering.h"
#include "stock/math/scalar/scalar.h"

void graphics::ordering_far_first ( const float* places, int32_t count, const float* toward, uint32_t* out ) {

	stock::list < uint32_t > keys;
	stock::list < uint32_t > places_low;
	stock::list < int32_t > low;
	stock::list < int32_t > high;
	float most = 0.0f;

	if ( count <= 0 )
		return;

	keys.resize ( count );
	places_low.resize ( count );
	low.fill ( ORDERING_DIGITS, 0 );
	high.fill ( ORDERING_DIGITS, 0 );

	for ( int32_t i = 0; i < count; i++ ) {

		float deep = places [ i * 3ll ] * toward [ 0 ] + places [ i * 3ll + 1 ] * toward [ 1 ] + places [ i * 3ll + 2 ] * toward [ 2 ];

		most = i == 0 ? deep : stock::max ( most, deep );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		float deep = places [ i * 3ll ] * toward [ 0 ] + places [ i * 3ll + 1 ] * toward [ 1 ] + places [ i * 3ll + 2 ] * toward [ 2 ];
		uint32_t key = stock::float_bits ( stock::max ( most - deep, 0.0f ) );

		keys [ i ] = key;
		low [ static_cast < int32_t > ( key & 0xFFFFu ) ]++;
		high [ static_cast < int32_t > ( key >> 16 ) ]++;

	}

	int32_t low_sum = 0;
	int32_t high_sum = 0;

	for ( int32_t d = 0; d < ORDERING_DIGITS; d++ ) {

		int32_t low_here = low [ d ];
		int32_t high_here = high [ d ];

		low [ d ] = low_sum;
		high [ d ] = high_sum;
		low_sum += low_here;
		high_sum += high_here;

	}

	for ( int32_t i = 0; i < count; i++ )
		places_low [ low [ static_cast < int32_t > ( keys [ i ] & 0xFFFFu ) ]++ ] = static_cast < uint32_t > ( i );

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t which = places_low [ i ];

		out [ high [ static_cast < int32_t > ( keys [ static_cast < int32_t > ( which ) ] >> 16 ) ]++ ] = which;

	}

}

bool graphics::ordering_toward ( const float* model, const float* view_projection, float* out ) {

	float row [ 3 ] = { view_projection [ 3 ], view_projection [ 7 ], view_projection [ 11 ] };

	if ( row [ 0 ] * row [ 0 ] + row [ 1 ] * row [ 1 ] + row [ 2 ] * row [ 2 ] < 1.0e-12f )
		for ( int32_t c = 0; c < 3; c++ )
			row [ c ] = -view_projection [ c * 4 + 2 ];

	float sum = 0.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		out [ c ] = model [ c * 4 ] * row [ 0 ] + model [ c * 4 + 1 ] * row [ 1 ] + model [ c * 4 + 2 ] * row [ 2 ];
		sum += out [ c ] * out [ c ];

	}

	if ( !( sum > 0.0f ) || !stock::is_finite ( sum ) )
		return false;

	float by = 1.0f / stock::sqrt ( sum );

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] *= by;

	return true;

}

bool graphics::ordering_seen ( const float* model, const float* view_projection, const float* low, const float* high ) {

	int32_t outside [ 5 ] = { };

	for ( int32_t corner = 0; corner < 8; corner++ ) {

		const float at [ 3 ] = { corner & 1 ? high [ 0 ] : low [ 0 ], corner & 2 ? high [ 1 ] : low [ 1 ], corner & 4 ? high [ 2 ] : low [ 2 ] };
		float world [ 3 ] = { };
		float clip [ 4 ] = { };

		for ( int32_t r = 0; r < 3; r++ )
			world [ r ] = model [ r ] * at [ 0 ] + model [ 4 + r ] * at [ 1 ] + model [ 8 + r ] * at [ 2 ] + model [ 12 + r ];

		for ( int32_t r = 0; r < 4; r++ )
			clip [ r ] = view_projection [ r ] * world [ 0 ] + view_projection [ 4 + r ] * world [ 1 ] + view_projection [ 8 + r ] * world [ 2 ] + view_projection [ 12 + r ];

		outside [ 0 ] += clip [ 0 ] < -clip [ 3 ] ? 1 : 0;
		outside [ 1 ] += clip [ 0 ] > clip [ 3 ] ? 1 : 0;
		outside [ 2 ] += clip [ 1 ] < -clip [ 3 ] ? 1 : 0;
		outside [ 3 ] += clip [ 1 ] > clip [ 3 ] ? 1 : 0;
		outside [ 4 ] += clip [ 3 ] < 0.0f ? 1 : 0;

	}

	for ( int32_t one : outside )
		if ( one == 8 )
			return false;

	return true;

}