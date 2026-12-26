#include "image/silhouette/silhouette.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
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

bool image::silhouette_clear ( const picture& from, const silhouette_window& window ) {

	for ( int32_t y = window.y; y < window.y + window.height; y++ ) {

		const uint8_t* row = from.row ( y );

		for ( int32_t x = window.x; x < window.x + window.width; x++ )
			if ( row [ x * 4 + 3 ] != 0 )
				return false;

	}

	return true;

}

bool image::silhouette_boxes ( const picture& from, int32_t apart, int32_t least, stock::list < silhouette_window >& out ) {

	stock::list < uint8_t > seen;
	stock::list < int32_t > open;

	out.clear ( );
	seen.fill ( from.width * from.height, 0 );

	for ( int32_t start = 0; start < seen.count ( ); start++ ) {

		int32_t left = start % from.width;
		int32_t right = left;
		int32_t top = start / from.width;
		int32_t bottom = top;

		if ( seen [ start ] || from.row ( top ) [ left * 4 + 3 ] == 0 )
			continue;

		if ( out.count ( ) >= SILHOUETTE_BOXES_MOST )
			return false;

		seen [ start ] = 1;
		open.clear ( );
		open.push ( start );

		while ( !open.empty ( ) ) {

			int32_t x = open.back ( ) % from.width;
			int32_t y = open.back ( ) / from.width;

			open.pop ( );
			left = stock::min ( left, x );
			right = stock::max ( right, x );
			top = stock::min ( top, y );
			bottom = stock::max ( bottom, y );

			for ( int32_t down = stock::max ( y - 1, 0 ); down <= stock::min ( y + 1, from.height - 1 ); down++ ) {

				for ( int32_t across = stock::max ( x - 1, 0 ); across <= stock::min ( x + 1, from.width - 1 ); across++ ) {

					int32_t place = down * from.width + across;

					if ( seen [ place ] || from.row ( down ) [ across * 4 + 3 ] == 0 )
						continue;

					seen [ place ] = 1;
					open.push ( place );

				}

			}

		}

		out.push ( { left, top, right - left + 1, bottom - top + 1 } );

	}

	silhouette_gather ( out, apart );

	for ( int32_t i = out.count ( ) - 1; i >= 0; i-- )
		if ( out [ i ].width < least && out [ i ].height < least )
			out.remove ( i );

	silhouette_order ( out );

	return true;

}

bool image::silhouette_meets ( const silhouette_window& a, const silhouette_window& b, int32_t apart ) {

	return a.x - ( b.x + b.width ) < apart && b.x - ( a.x + a.width ) < apart && a.y - ( b.y + b.height ) < apart && b.y - ( a.y + a.height ) < apart;

}

void image::silhouette_gather ( stock::list < silhouette_window >& boxes, int32_t apart ) {

	stock::list < silhouette_window > kept;

	for ( silhouette_window box : boxes ) {

		bool grown = true;

		while ( grown ) {

			grown = false;

			for ( int32_t i = kept.count ( ) - 1; i >= 0; i-- ) {

				const silhouette_window other = kept [ i ];

				if ( !silhouette_meets ( box, other, apart ) )
					continue;

				int32_t right = stock::max ( box.x + box.width, other.x + other.width );
				int32_t bottom = stock::max ( box.y + box.height, other.y + other.height );

				box.x = stock::min ( box.x, other.x );
				box.y = stock::min ( box.y, other.y );
				box.width = right - box.x;
				box.height = bottom - box.y;
				kept [ i ] = kept.back ( );
				kept.pop ( );
				grown = true;

			}

		}

		kept.push ( box );

	}

	boxes = stock::move ( kept );

}

void image::silhouette_order ( stock::list < silhouette_window >& boxes ) {

	stock::list < silhouette_window > line;
	stock::list < silhouette_window > ordered;

	stock::sort_stable ( boxes, [ ] ( const silhouette_window& a, const silhouette_window& b ) { return a.y != b.y ? a.y < b.y : a.x < b.x; } );

	for ( int32_t from = 0; from < boxes.count ( ); ) {

		int32_t to = from;
		int32_t bottom = boxes [ from ].y + boxes [ from ].height;

		line.clear ( );

		for ( ; to < boxes.count ( ) && ( stock::min ( bottom, boxes [ to ].y + boxes [ to ].height ) - boxes [ to ].y ) * 2 >= stock::min ( boxes [ from ].height, boxes [ to ].height ); to++ )
			line.push ( boxes [ to ] );

		stock::sort_stable ( line, [ ] ( const silhouette_window& a, const silhouette_window& b ) { return a.x < b.x; } );

		for ( const silhouette_window& one : line )
			ordered.push ( one );

		from = to;

	}

	boxes = stock::move ( ordered );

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