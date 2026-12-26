#include "play/tilerims/tilerims.h"
#include "stock/essentials/basics/basics.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool play::tilerims_before ( tilerims_point a, tilerims_point b ) {

	return a.y != b.y ? a.y < b.y : a.x < b.x;

}

bool play::tilerims_same ( tilerims_point a, tilerims_point b ) {

	return a.x == b.x && a.y == b.y;

}

int64_t play::tilerims_turn ( tilerims_point a, tilerims_point b, tilerims_point c ) {

	return ( static_cast < int64_t > ( b.x ) - a.x ) * ( static_cast < int64_t > ( c.y ) - b.y ) - ( static_cast < int64_t > ( b.y ) - a.y ) * ( static_cast < int64_t > ( c.x ) - b.x );

}

bool play::tilerims_along ( tilerims_point a, tilerims_point b, tilerims_point c ) {

	return ( static_cast < int64_t > ( b.x ) - a.x ) * ( static_cast < int64_t > ( c.x ) - b.x ) + ( static_cast < int64_t > ( b.y ) - a.y ) * ( static_cast < int64_t > ( c.y ) - b.y ) > 0;

}

bool play::tilerims_left_of ( tilerims_point before, tilerims_point at, tilerims_point a, tilerims_point b ) {

	int64_t turn_a = tilerims_turn ( before, at, a );
	int64_t turn_b = tilerims_turn ( before, at, b );
	int32_t side_a = turn_a > 0 ? 2 : turn_a == 0 && tilerims_along ( before, at, a ) ? 1 : 0;
	int32_t side_b = turn_b > 0 ? 2 : turn_b == 0 && tilerims_along ( before, at, b ) ? 1 : 0;

	if ( side_a != side_b )
		return side_a > side_b;

	return ( static_cast < int64_t > ( b.x ) - at.x ) * ( static_cast < int64_t > ( a.y ) - at.y ) - ( static_cast < int64_t > ( b.y ) - at.y ) * ( static_cast < int64_t > ( a.x ) - at.x ) > 0;

}

int32_t play::tilerims_cell ( const tiling_map& map, const tilework_rules* rules, int32_t x, int32_t y, tilerims_point* out ) {

	uint32_t tile = tiling_at ( map, x, y );
	tilework_tile kind = rules ? tilework_of ( *rules, tile ) : tilework_tile ( );
	stock::vector2 corners [ TILEWORK_CORNERS_MOST ];
	double middle_x = 0.0;
	double middle_y = 0.0;
	int64_t area = 0;

	if ( tile == 0 || kind.open )
		return 0;

	int32_t count = kind.form == TILEWORK_NONE ? tiling_outline ( map, 1, 1, corners ) : tiling_form ( map, rules->forms [ kind.form ], tiling_flip_at ( map, x, y ), corners );

	tiling_middle ( map, x, y, middle_x, middle_y );

	for ( int32_t i = 0; i < count; i++ ) {

		out [ i ].x = static_cast < int32_t > ( stock::floor ( ( middle_x + static_cast < double > ( corners [ i ].x ) ) / static_cast < double > ( map.cell [ 0 ] ) * TILERIMS_STEPS + 0.5 ) );
		out [ i ].y = static_cast < int32_t > ( stock::floor ( ( middle_y + static_cast < double > ( corners [ i ].y ) ) / static_cast < double > ( map.cell [ 1 ] ) * TILERIMS_STEPS + 0.5 ) );

	}

	for ( int32_t i = 1; i + 1 < count; i++ )
		area += tilerims_turn ( out [ 0 ], out [ i ], out [ i + 1 ] );

	for ( int32_t i = 0; area < 0 && i < count / 2; i++ )
		stock::swap ( out [ i ], out [ count - 1 - i ] );

	return area == 0 ? 0 : count;

}

void play::tilerims_split ( const tilerims_side& side, const tilerims_point* near, int32_t count, stock::list < tilerims_side >& out ) {

	tilerims_side left = side;

	for ( bool cut = true; cut; ) {

		tilerims_point nearest = left.to;

		cut = false;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( tilerims_same ( near [ i ], left.from ) || tilerims_turn ( left.from, near [ i ], nearest ) != 0 || !tilerims_along ( left.from, near [ i ], nearest ) )
				continue;

			nearest = near [ i ];
			cut = true;

		}

		tilerims_side made;

		made.from = left.from;
		made.to = nearest;
		out.push ( made );
		left.from = nearest;

	}

}

int32_t play::tilerims_beside ( const tiling_map& map, int32_t stride, int32_t out [ 4 ] [ TILEWORK_CORNERS_MOST ] ) {

	stock::vector2 corners [ TILEWORK_CORNERS_MOST ];
	int32_t count = tiling_outline ( map, 1, 1, corners );

	for ( int32_t parity = 0; parity < 4; parity++ ) {

		int32_t x = 2 + ( parity & 1 );
		int32_t y = 2 + ( parity >> 1 );
		double middle_x = 0.0;
		double middle_y = 0.0;

		tiling_middle ( map, x, y, middle_x, middle_y );

		for ( int32_t i = 0; i < count; i++ ) {

			double wanted_x = middle_x + corners [ i ].x + corners [ ( i + 1 ) % count ].x;
			double wanted_y = middle_y + corners [ i ].y + corners [ ( i + 1 ) % count ].y;
			double nearest = 0.0;
			bool any = false;

			for ( int32_t k = 0; k < 9; k++ ) {

				int32_t beside_x = x;
				int32_t beside_y = y;
				double at_x = 0.0;
				double at_y = 0.0;

				if ( !tiling_neighbor ( map, k / 3, k % 3, beside_x, beside_y ) || ( beside_x == x && beside_y == y ) )
					continue;

				tiling_middle ( map, beside_x, beside_y, at_x, at_y );

				double far = stock::abs ( at_x - wanted_x ) + stock::abs ( at_y - wanted_y );

				if ( any && far >= nearest )
					continue;

				any = true;
				nearest = far;
				out [ parity ] [ i ] = ( beside_y - y ) * stride + beside_x - x;

			}

		}

	}

	return count;

}

void play::tilerims_sides ( const tiling_map& map, stock::list < tilerims_side >& out ) {

	const tilework_rules* rules = tiling_rules ( map );
	bool shaped = rules && !rules->forms.empty ( );
	tiling_range all = tiling_stored ( map, nullptr );
	int32_t across = static_cast < int32_t > ( all.last_x );
	int32_t down = static_cast < int32_t > ( all.last_y );
	int32_t stride = across + 2;
	int32_t beside [ 4 ] [ TILEWORK_CORNERS_MOST ] = { };
	int32_t whole = tilerims_beside ( map, stride, beside );
	stock::list < uint8_t > kinds;
	stock::list < uint8_t > cells;

	tiling_kinds ( rules, kinds );
	cells.fill ( stride * ( down + 2 ), TILING_NOTHING );

	for ( int32_t y = 0; y < down; y++ )
		tiling_row_kinds ( map, kinds, 0, y, across, cells.data ( ) + ( y + 1 ) * stride + 1 );

	for ( int32_t y = 0; y < down; y++ ) {

		for ( int32_t x = 0; x < across; x++ ) {

			tilerims_point corners [ TILEWORK_CORNERS_MOST ];
			tilerims_point near [ TILERIMS_NEAR_MOST ];
			const uint8_t* kind = cells.data ( ) + ( y + 1 ) * stride + x + 1;
			const int32_t* to = beside [ ( y & 1 ) * 2 + ( x & 1 ) ];
			int32_t hidden = 0;
			int32_t around = 0;

			if ( *kind == TILING_NOTHING )
				continue;

			for ( int32_t i = 0; *kind == TILING_WHOLE && i < whole; i++ )
				hidden |= kind [ to [ i ] ] == TILING_WHOLE ? 1 << i : 0;

			if ( hidden == ( 1 << whole ) - 1 )
				continue;

			int32_t count = tilerims_cell ( map, rules, x, y, corners );

			for ( int32_t i = 0; shaped && count > 0 && i < 9; i++ ) {

				int32_t beside_x = x;
				int32_t beside_y = y;

				if ( tiling_neighbor ( map, i / 3, i % 3, beside_x, beside_y ) && ( beside_x != x || beside_y != y ) )
					around += tilerims_cell ( map, rules, beside_x, beside_y, near + around );

			}

			for ( int32_t i = 0; i < count; i++ ) {

				tilerims_side side;

				if ( hidden & 1 << i )
					continue;

				side.from = corners [ i ];
				side.to = corners [ ( i + 1 ) % count ];

				if ( !tilerims_same ( side.from, side.to ) )
					tilerims_split ( side, near, around, out );

			}

		}

	}

}

void play::tilerims_cancel ( stock::list < tilerims_side >& sides ) {

	stock::list < tilerims_side > kept;

	stock::sort_stable ( sides, [ ] ( const tilerims_side& a, const tilerims_side& b ) {

		bool turned_a = tilerims_before ( a.to, a.from );
		bool turned_b = tilerims_before ( b.to, b.from );
		tilerims_point low_a = turned_a ? a.to : a.from;
		tilerims_point low_b = turned_b ? b.to : b.from;

		if ( !tilerims_same ( low_a, low_b ) )
			return tilerims_before ( low_a, low_b );

		return tilerims_before ( turned_a ? a.from : a.to, turned_b ? b.from : b.to );

	} );

	for ( int32_t i = 0; i < sides.count ( ); ) {

		int32_t end = i;
		int32_t ahead = 0;
		int32_t back = 0;
		tilerims_side turned;

		turned.from = sides [ i ].to;
		turned.to = sides [ i ].from;

		for ( ; end < sides.count ( ); end++ ) {

			bool same = tilerims_same ( sides [ end ].from, sides [ i ].from ) && tilerims_same ( sides [ end ].to, sides [ i ].to );

			if ( !same && !( tilerims_same ( sides [ end ].from, turned.from ) && tilerims_same ( sides [ end ].to, turned.to ) ) )
				break;

			ahead += same ? 1 : 0;
			back += same ? 0 : 1;

		}

		for ( int32_t k = back; k < ahead; k++ )
			kept.push ( sides [ i ] );

		for ( int32_t k = ahead; k < back; k++ )
			kept.push ( turned );

		i = end;

	}

	stock::sort_stable ( kept, [ ] ( const tilerims_side& a, const tilerims_side& b ) {

		return tilerims_before ( a.from, b.from );

	} );

	sides = stock::move ( kept );

}

int32_t play::tilerims_next ( const stock::list < tilerims_side >& sides, tilerims_point before, tilerims_point at ) {

	int32_t low = 0;
	int32_t high = sides.count ( );
	int32_t best = -1;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( tilerims_before ( sides [ middle ].from, at ) )
			low = middle + 1;
		else
			high = middle;

	}

	for ( int32_t i = low; i < sides.count ( ) && tilerims_same ( sides [ i ].from, at ); i++ )
		if ( !sides [ i ].used && ( best < 0 || tilerims_left_of ( before, at, sides [ i ].to, sides [ best ].to ) ) )
			best = i;

	return best;

}

void play::tilerims_trace ( const tiling_map& map, tilerims_rims& out ) {

	stock::list < tilerims_side > sides;
	stock::list < tilerims_point > loop;

	out.points.clear ( );
	out.ends.clear ( );

	if ( !map.cells || map.cell [ 0 ] == 0.0f || map.cell [ 1 ] == 0.0f )
		return;

	tilerims_sides ( map, sides );
	tilerims_cancel ( sides );

	for ( int32_t first = 0; first < sides.count ( ); first++ ) {

		if ( sides [ first ].used )
			continue;

		loop.clear ( );

		for ( int32_t at = first; at >= 0; at = tilerims_next ( sides, sides [ at ].from, sides [ at ].to ) ) {

			sides [ at ].used = true;
			loop.push ( sides [ at ].from );

			if ( tilerims_same ( sides [ at ].to, sides [ first ].from ) )
				break;

		}

		int32_t count = loop.count ( );
		int32_t started = out.points.count ( );

		for ( int32_t i = 0; i < count; i++ ) {

			tilerims_point before = loop [ ( i + count - 1 ) % count ];
			tilerims_point after = loop [ ( i + 1 ) % count ];

			if ( tilerims_turn ( before, loop [ i ], after ) == 0 && tilerims_along ( before, loop [ i ], after ) )
				continue;

			out.points.push ( { static_cast < float > ( loop [ i ].x / TILERIMS_STEPS * static_cast < double > ( map.cell [ 0 ] ) ), static_cast < float > ( loop [ i ].y / TILERIMS_STEPS * static_cast < double > ( map.cell [ 1 ] ) ) } );

		}

		if ( out.points.count ( ) - started < 3 )
			out.points.resize ( started );
		else
			out.ends.push ( out.points.count ( ) );

	}

}