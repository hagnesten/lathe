#include "image/silhouette/silhouette.h"
#include "stock/math/scalar/scalar.h"

void image::silhouette_label ( const picture& from, const silhouette_window& window, stock::list < int32_t >& labels, stock::list < silhouette_island >& islands ) {

	stock::list < int32_t > open;
	int32_t cells = window.width * window.height;

	labels.fill ( cells, 0 );
	islands.clear ( );

	for ( int32_t start = 0; start < cells; start++ ) {

		int32_t label = islands.count ( ) + 1;

		auto take = [ & ] ( int32_t x, int32_t y ) {

			if ( x < 0 || y < 0 || x >= window.width || y >= window.height || labels [ y * window.width + x ] != 0 || from.pixels [ ( ( window.y + y ) * from.width + window.x + x ) * 4 + 3 ] < SILHOUETTE_SOLID )
				return;

			labels [ y * window.width + x ] = label;
			open.push ( y * window.width + x );

		};

		open.clear ( );
		take ( start % window.width, start / window.width );

		for ( int32_t i = 0; i < open.count ( ); i++ ) {

			int32_t x = open [ i ] % window.width;
			int32_t y = open [ i ] / window.width;

			take ( x + 1, y );
			take ( x - 1, y );
			take ( x, y + 1 );
			take ( x, y - 1 );

		}

		if ( !open.empty ( ) )
			islands.push ( { start, open.count ( ) } );

	}

}

bool image::silhouette_trace ( const picture& from, const silhouette_window& window, stock::list < stock::vector2 >& out ) {

	stock::list < int32_t > labels;
	stock::list < silhouette_island > islands;
	int32_t largest = 0;

	out.clear ( );
	silhouette_label ( from, window, labels, islands );

	for ( int32_t i = 1; i < islands.count ( ); i++ )
		if ( islands [ i ].pixels > islands [ largest ].pixels )
			largest = i;

	if ( !islands.empty ( ) )
		silhouette_walk ( labels, window, largest + 1, islands [ largest ].start, out );

	return !islands.empty ( );

}

void image::silhouette_walk ( const stock::list < int32_t >& labels, const silhouette_window& window, int32_t label, int32_t start, stock::list < stock::vector2 >& out ) {

	const int32_t ways [ 4 ] [ 2 ] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };

	auto holds = [ & ] ( int32_t x, int32_t y ) {

		return x >= 0 && y >= 0 && x < window.width && y < window.height && labels [ y * window.width + x ] == label;

	};

	int32_t first_x = start % window.width;
	int32_t first_y = start / window.width;
	int32_t x = first_x;
	int32_t y = first_y;
	int32_t way = 0;

	do {

		out.push ( { static_cast < float > ( x ), static_cast < float > ( y ) } );

		for ( ;; ) {

			x += ways [ way ] [ 0 ];
			y += ways [ way ] [ 1 ];

			int32_t ahead_x = ways [ way ] [ 0 ];
			int32_t ahead_y = ways [ way ] [ 1 ];
			bool left = holds ( x + ( ahead_x + ahead_y - 1 ) / 2, y + ( ahead_y - ahead_x - 1 ) / 2 );
			bool right = holds ( x + ( ahead_x - ahead_y - 1 ) / 2, y + ( ahead_x + ahead_y - 1 ) / 2 );

			if ( right && !left )
				continue;

			way = right ? ( way + 3 ) % 4 : ( way + 1 ) % 4;

			break;

		}

	} while ( x != first_x || y != first_y || way != 0 );

}

float image::silhouette_off ( stock::vector2 point, stock::vector2 from, stock::vector2 to ) {

	stock::vector2 way = to - from;
	float along = stock::length_squared ( way );
	float part = along > 0.0f ? stock::clamp ( stock::dot ( point - from, way ) / along, 0.0f, 1.0f ) : 0.0f;

	return stock::distance ( point, from + way * part );

}

void image::silhouette_keep ( const stock::list < stock::vector2 >& points, int32_t from, int32_t to, float tolerance, stock::list < uint8_t >& kept ) {

	stock::list < int32_t > open;

	open.push ( from );
	open.push ( to );

	while ( open.count ( ) > 0 ) {

		int32_t end = open.back ( );

		open.pop ( );

		int32_t begin = open.back ( );

		open.pop ( );

		int32_t farthest = begin;
		float most = tolerance;

		for ( int32_t i = begin + 1; i < end; i++ ) {

			float off = silhouette_off ( points [ i ], points [ begin ], points [ end % points.count ( ) ] );

			if ( off <= most )
				continue;

			most = off;
			farthest = i;

		}

		if ( farthest == begin )
			continue;

		kept [ farthest ] = 1;
		open.push ( begin );
		open.push ( farthest );
		open.push ( farthest );
		open.push ( end );

	}

}

void image::silhouette_simplify ( const stock::list < stock::vector2 >& points, float tolerance, stock::list < stock::vector2 >& out ) {

	stock::list < uint8_t > kept;
	int32_t opposite = 0;

	out.clear ( );

	if ( points.empty ( ) )
		return;

	kept.fill ( points.count ( ), 0 );

	for ( int32_t i = 1; i < points.count ( ); i++ )
		if ( stock::distance ( points [ i ], points [ 0 ] ) > stock::distance ( points [ opposite ], points [ 0 ] ) )
			opposite = i;

	kept [ 0 ] = 1;
	kept [ opposite ] = 1;
	silhouette_keep ( points, 0, opposite, tolerance, kept );
	silhouette_keep ( points, opposite, points.count ( ), tolerance, kept );

	for ( int32_t i = 0; i < points.count ( ); i++ )
		if ( kept [ i ] )
			out.push ( points [ i ] );

}