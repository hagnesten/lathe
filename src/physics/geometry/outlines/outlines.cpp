#include "physics/geometry/outlines/outlines.h"
#include "stock/math/scalar/scalar.h"

void physics::outlines_clean ( stock::list < stock::vector2 >& points, bool closed ) {

	int32_t kept = 0;

	for ( int32_t i = 0; i < points.count ( ); i++ )
		if ( kept == 0 || stock::distance ( points [ kept - 1 ], points [ i ] ) > OUTLINES_SAME )
			points [ kept++ ] = points [ i ];

	while ( closed && kept > 1 && stock::distance ( points [ 0 ], points [ kept - 1 ] ) <= OUTLINES_SAME )
		kept--;

	points.cut ( kept );

}

float physics::outlines_area ( const stock::list < stock::vector2 >& points ) {

	float twice = 0.0f;

	for ( int32_t i = 0; i < points.count ( ); i++ )
		twice += stock::cross ( points [ i ], points [ ( i + 1 ) % points.count ( ) ] );

	return twice * 0.5f;

}

void physics::outlines_reverse ( stock::list < stock::vector2 >& points ) {

	for ( int32_t i = 0; i < points.count ( ) / 2; i++ )
		stock::swap ( points [ i ], points [ points.count ( ) - 1 - i ] );

}

float physics::outlines_corner ( stock::vector2 a, stock::vector2 b, stock::vector2 c ) {

	return stock::cross ( b - a, c - b );

}

bool physics::outlines_cross ( const stock::list < stock::vector2 >& points ) {

	int32_t count = points.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector2 a = points [ i ];
		stock::vector2 b = points [ ( i + 1 ) % count ];

		for ( int32_t j = i + 2; j < count; j++ ) {

			if ( ( j + 1 ) % count == i )
				continue;

			stock::vector2 c = points [ j ];
			stock::vector2 d = points [ ( j + 1 ) % count ];
			stock::vector2 apart = stock::max ( stock::min ( a, b ) - stock::max ( c, d ), stock::min ( c, d ) - stock::max ( a, b ) );

			if ( apart.x <= 0.0f && apart.y <= 0.0f && outlines_corner ( a, b, c ) * outlines_corner ( a, b, d ) <= 0.0f && outlines_corner ( c, d, a ) * outlines_corner ( c, d, b ) <= 0.0f )
				return true;

		}

	}

	return false;

}

void physics::outlines_split ( const stock::list < stock::vector2 >& points, stock::list < outline_loop >& out ) {

	stock::list < int32_t > left;

	out.clear ( );

	for ( int32_t i = 0; i < points.count ( ); i++ )
		left.push ( i );

	while ( left.count ( ) >= 3 ) {

		int32_t at = outlines_ear ( points, left );
		int32_t before = left [ ( at + left.count ( ) - 1 ) % left.count ( ) ];
		int32_t after = left [ ( at + 1 ) % left.count ( ) ];

		if ( outlines_corner ( points [ before ], points [ left [ at ] ], points [ after ] ) > 0.0f ) {

			outline_loop& made = out.emplace ( );

			made.corners.push ( before );
			made.corners.push ( left [ at ] );
			made.corners.push ( after );

		}

		left.remove ( at );

	}

	for ( int32_t i = 0; i < out.count ( ); i++ ) {

		for ( int32_t j = i + 1; j < out.count ( ); j++ ) {

			if ( !outlines_join ( points, out [ i ], out [ j ] ) )
				continue;

			out.remove ( j );
			j = i;

		}

	}

}

int32_t physics::outlines_ear ( const stock::list < stock::vector2 >& points, const stock::list < int32_t >& left ) {

	int32_t count = left.count ( );
	int32_t flattest = 0;
	float least = stock::float_most;

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector2 a = points [ left [ ( i + count - 1 ) % count ] ];
		stock::vector2 b = points [ left [ i ] ];
		stock::vector2 c = points [ left [ ( i + 1 ) % count ] ];
		float turn = outlines_corner ( a, b, c );
		bool clear = turn > 0.0f;

		for ( int32_t j = 2; clear && j < count - 1; j++ ) {

			stock::vector2 p = points [ left [ ( i + j ) % count ] ];

			clear = p == a || p == b || p == c || !( outlines_corner ( a, b, p ) >= 0.0f && outlines_corner ( b, c, p ) >= 0.0f && outlines_corner ( c, a, p ) >= 0.0f );

		}

		if ( clear )
			return i;

		if ( stock::abs ( turn ) < least ) {

			least = stock::abs ( turn );
			flattest = i;

		}

	}

	return flattest;

}

bool physics::outlines_join ( const stock::list < stock::vector2 >& points, outline_loop& into, const outline_loop& other ) {

	int32_t count = into.corners.count ( );
	int32_t others = other.corners.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t from = into.corners [ i ];
		int32_t to = into.corners [ ( i + 1 ) % count ];
		int32_t at = other.corners.find ( to );

		if ( at < 0 || other.corners [ ( at + 1 ) % others ] != from )
			continue;

		stock::list < int32_t > whole;

		for ( int32_t k = 0; k < count; k++ )
			whole.push ( into.corners [ ( i + 1 + k ) % count ] );

		for ( int32_t k = 2; k < others; k++ )
			whole.push ( other.corners [ ( at + k ) % others ] );

		for ( int32_t k = 0; k < whole.count ( ); k++ )
			if ( outlines_corner ( points [ whole [ k ] ], points [ whole [ ( k + 1 ) % whole.count ( ) ] ], points [ whole [ ( k + 2 ) % whole.count ( ) ] ] ) < 0.0f )
				return false;

		into.corners = stock::move ( whole );

		return true;

	}

	return false;

}

bool physics::outlines_solid ( const stock::list < stock::vector2 >& points, const outline_loop& loop, float depth, hull& out ) {

	stock::list < stock::vector3 > corners;
	stock::text why;

	for ( int32_t at : loop.corners ) {

		corners.push ( stock::widen ( points [ at ], -depth ) );
		corners.push ( stock::widen ( points [ at ], depth ) );

	}

	return hulls_build ( corners.data ( ), corners.count ( ), out, why );

}

void physics::outlines_ground ( const stock::list < stock::vector2 >& points, bool closed, float depth, stock::list < stock::vector3 >& corners, stock::list < int32_t >& faces ) {

	int32_t count = points.count ( );

	corners.clear ( );
	faces.clear ( );

	for ( stock::vector2 point : points ) {

		corners.push ( stock::widen ( point, -depth ) );
		corners.push ( stock::widen ( point, depth ) );

	}

	for ( int32_t i = 0; i < ( closed ? count : count - 1 ); i++ ) {

		int32_t from = i * 2;
		int32_t to = ( i + 1 ) % count * 2;
		const int32_t made [ 6 ] = { from, to + 1, to, from, from + 1, to + 1 };

		for ( int32_t corner : made )
			faces.push ( corner );

	}

}