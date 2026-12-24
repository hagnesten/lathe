#pragma once

#include "basics.h"
#include "graphics.h"
#include "engine.h"

namespace lathe {

	extern const engine* engine_calls;

	inline float sqrt ( float value ) {

		return __builtin_sqrtf ( value );

	}

	inline float abs ( float value ) {

		return value < 0.0f ? -value : value;

	}

	inline float min ( float a, float b ) {

		return a < b ? a : b;

	}

	inline float max ( float a, float b ) {

		return a > b ? a : b;

	}

	inline int32_t min ( int32_t a, int32_t b ) {

		return a < b ? a : b;

	}

	inline int32_t max ( int32_t a, int32_t b ) {

		return a > b ? a : b;

	}

	inline float clamp ( float value, float low, float high ) {

		return value < low ? low : value > high ? high : value;

	}

	inline float sin ( float value ) {

		return engine_calls->sine ( value );

	}

	inline float cos ( float value ) {

		return engine_calls->cosine ( value );

	}

	inline float atan2 ( float y, float x ) {

		return engine_calls->arc_tangent ( y, x );

	}

	inline float turn_between ( float from, float to ) {

		float turn = to - from;

		return turn > LATHE_PI ? turn - 2.0f * LATHE_PI : turn < -LATHE_PI ? turn + 2.0f * LATHE_PI : turn;

	}

	inline float curve_slope ( float before, float after, float width_before, float width_after ) {

		if ( before * after <= 0.0f )
			return 0.0f;

		float weight_before = 2.0f * width_after + width_before;
		float weight_after = width_after + 2.0f * width_before;

		return ( weight_before + weight_after ) / ( weight_before / before + weight_after / after );

	}

	inline float curve_level ( const curve& from, float at ) {

		int32_t count = from.keys > 8 ? 8 : static_cast < int32_t > ( from.keys );
		int32_t order [ 8 ] = { };

		if ( count == 0 )
			return 1.0f;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t j = i;

			for ( ; j > 0 && from.at [ order [ j - 1 ] ] > from.at [ i ]; j-- )
				order [ j ] = order [ j - 1 ];

			order [ j ] = i;

		}

		if ( at <= from.at [ order [ 0 ] ] )
			return from.level [ order [ 0 ] ];

		if ( at >= from.at [ order [ count - 1 ] ] )
			return from.level [ order [ count - 1 ] ];

		int32_t k = 0;

		while ( k + 2 < count && at >= from.at [ order [ k + 1 ] ] )
			k++;

		float widths [ 3 ] = { };
		float rises [ 3 ] = { };

		for ( int32_t i = 0; i < 3; i++ ) {

			int32_t left = k + i - 1;

			if ( left < 0 || left + 1 >= count )
				continue;

			widths [ i ] = max ( from.at [ order [ left + 1 ] ] - from.at [ order [ left ] ], 1e-6f );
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

	inline vector4 gradient_color ( const gradient& from, float at ) {

		int32_t count = from.keys > 8 ? 8 : static_cast < int32_t > ( from.keys );
		int32_t below = -1;
		int32_t above = -1;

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
			return { 1.0f, 1.0f, 1.0f, 1.0f };

		const vector4& low = from.colors [ below ];
		const vector4& high = from.colors [ above ];
		float span = from.at [ above ] - from.at [ below ];
		float share = span > 0.0f ? clamp ( ( at - from.at [ below ] ) / span, 0.0f, 1.0f ) : 0.0f;

		return { low.x + ( high.x - low.x ) * share, low.y + ( high.y - low.y ) * share, low.z + ( high.z - low.z ) * share, low.w + ( high.w - low.w ) * share };

}

}