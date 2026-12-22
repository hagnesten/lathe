#include "image/blocks/fitting/fitting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void image::fitting_line ( const block_points& points, float* from, float* to ) {

	float middle [ 4 ] = { };
	float spread [ 4 ] [ 4 ] = { };
	float axis [ 4 ] = { };
	int32_t widest = 0;

	for ( int32_t i = 0; i < points.count; i++ )
		for ( int32_t c = 0; c < points.channels; c++ )
			middle [ c ] += points.values [ i ] [ c ] / static_cast < float > ( points.count );

	for ( int32_t i = 0; i < points.count; i++ )
		for ( int32_t a = 0; a < points.channels; a++ )
			for ( int32_t b = 0; b < points.channels; b++ )
				spread [ a ] [ b ] += ( points.values [ i ] [ a ] - middle [ a ] ) * ( points.values [ i ] [ b ] - middle [ b ] );

	for ( int32_t c = 1; c < points.channels; c++ )
		if ( spread [ c ] [ c ] > spread [ widest ] [ widest ] )
			widest = c;

	for ( int32_t c = 0; c < points.channels; c++ ) {

		axis [ c ] = spread [ widest ] [ c ];
		from [ c ] = middle [ c ];
		to [ c ] = middle [ c ];

	}

	if ( spread [ widest ] [ widest ] <= 0.0f )
		return;

	for ( int32_t turn = 0; turn < 8; turn++ ) {

		float next [ 4 ] = { };
		float most = 0.0f;

		for ( int32_t a = 0; a < points.channels; a++ ) {

			for ( int32_t b = 0; b < points.channels; b++ )
				next [ a ] += spread [ a ] [ b ] * axis [ b ];

			most = stock::max ( most, stock::abs ( next [ a ] ) );

		}

		if ( most <= 0.0f )
			break;

		for ( int32_t c = 0; c < points.channels; c++ )
			axis [ c ] = next [ c ] / most;

	}

	float length = 0.0f;
	float least = 0.0f;
	float most = 0.0f;

	for ( int32_t c = 0; c < points.channels; c++ )
		length += axis [ c ] * axis [ c ];

	for ( int32_t i = 0; i < points.count; i++ ) {

		float along = 0.0f;

		for ( int32_t c = 0; c < points.channels; c++ )
			along += ( points.values [ i ] [ c ] - middle [ c ] ) * axis [ c ] / length;

		least = stock::min ( least, along );
		most = stock::max ( most, along );

	}

	for ( int32_t c = 0; c < points.channels; c++ ) {

		from [ c ] = middle [ c ] + axis [ c ] * least;
		to [ c ] = middle [ c ] + axis [ c ] * most;

	}

}

bool image::fitting_solve ( const block_points& points, const float* shares, float* from, float* to ) {

	float near = 0.0f;
	float both = 0.0f;
	float far = 0.0f;
	float near_sum [ 4 ] = { };
	float far_sum [ 4 ] = { };

	for ( int32_t i = 0; i < points.count; i++ ) {

		float share = shares [ i ];
		float rest = 1.0f - share;

		near += rest * rest;
		both += rest * share;
		far += share * share;

		for ( int32_t c = 0; c < points.channels; c++ ) {

			near_sum [ c ] += points.values [ i ] [ c ] * rest;
			far_sum [ c ] += points.values [ i ] [ c ] * share;

		}

	}

	float whole = near * far - both * both;

	if ( whole < 0.0001f )
		return false;

	for ( int32_t c = 0; c < points.channels; c++ ) {

		from [ c ] = ( near_sum [ c ] * far - far_sum [ c ] * both ) / whole;
		to [ c ] = ( far_sum [ c ] * near - near_sum [ c ] * both ) / whole;

	}

	return true;

}

float image::fitting_spread ( const block_points& points ) {

	float from [ 4 ] = { };
	float to [ 4 ] = { };
	float length = 0.0f;
	float out = 0.0f;

	fitting_line ( points, from, to );

	for ( int32_t c = 0; c < points.channels; c++ )
		length += ( to [ c ] - from [ c ] ) * ( to [ c ] - from [ c ] );

	for ( int32_t i = 0; i < points.count; i++ ) {

		float along = 0.0f;
		float whole = 0.0f;

		for ( int32_t c = 0; c < points.channels; c++ ) {

			float away = points.values [ i ] [ c ] - from [ c ];

			along += away * ( to [ c ] - from [ c ] );
			whole += away * away;

		}

		out += length > 0.0f ? stock::max ( whole - along * along / length, 0.0f ) : whole;

	}

	return out;

}