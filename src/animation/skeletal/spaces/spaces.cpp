#include "animation/skeletal/spaces/spaces.h"
#include "stock/math/scalar/scalar.h"

void animation::spaces_weights ( const machine_state& state, float x, float y, float* out ) {

	int32_t count = state.points.count ( );

	for ( int32_t i = 0; i < count; i++ )
		out [ i ] = 0.0f;

	if ( count == 0 )
		return;

	if ( count == 1 ) {

		out [ 0 ] = 1.0f;

		return;

	}

	if ( state.y < 0 )
		spaces_line ( state, x, out );
	else
		spaces_plane ( state, x, y, out );

}

void animation::spaces_line ( const machine_state& state, float x, float* out ) {

	int32_t count = state.points.count ( );

	if ( !( x > state.points [ 0 ].x ) ) {

		out [ 0 ] = 1.0f;

		return;

	}

	if ( !( x < state.points [ count - 1 ].x ) ) {

		out [ count - 1 ] = 1.0f;

		return;

	}

	for ( int32_t i = 0; i + 1 < count; i++ ) {

		float low = state.points [ i ].x;
		float high = state.points [ i + 1 ].x;

		if ( x < low || x > high )
			continue;

		float share = high > low ? ( x - low ) / ( high - low ) : 0.0f;

		out [ i ] = 1.0f - share;
		out [ i + 1 ] = share;

		return;

	}

}

void animation::spaces_plane ( const machine_state& state, float x, float y, float* out ) {

	int32_t count = state.points.count ( );
	float total = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		float least = 1.0f;
		float ax = x - state.points [ i ].x;
		float ay = y - state.points [ i ].y;

		for ( int32_t j = 0; j < count; j++ ) {

			if ( j == i )
				continue;

			float bx = state.points [ j ].x - state.points [ i ].x;
			float by = state.points [ j ].y - state.points [ i ].y;
			float apart = bx * bx + by * by;

			if ( !( apart > 0.0f ) )
				continue;

			least = stock::min ( least, stock::clamp ( 1.0f - ( ax * bx + ay * by ) / apart, 0.0f, 1.0f ) );

		}

		out [ i ] = least;
		total += least;

	}

	if ( total > 0.0f ) {

		for ( int32_t i = 0; i < count; i++ )
			out [ i ] /= total;

		return;

	}

	int32_t nearest = 0;
	float best = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		float dx = x - state.points [ i ].x;
		float dy = y - state.points [ i ].y;
		float far = dx * dx + dy * dy;

		if ( i == 0 || far < best ) {

			best = far;
			nearest = i;

		}

	}

	out [ nearest ] = 1.0f;

}