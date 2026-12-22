#include "stock/math/polygons/polygons.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

float stock::polygon_cross ( vector2 origin, vector2 a, vector2 b ) {

	return ( a.x - origin.x ) * ( b.y - origin.y ) - ( a.y - origin.y ) * ( b.x - origin.x );

}

int32_t stock::polygon_hull ( const vector2* points, int32_t count, list < vector2 >& out ) {

	list < vector2 > sorted;

	out.clear ( );

	if ( !points || count <= 0 )
		return 0;

	sorted.add ( points, count );
	sort_stable ( sorted, [ ] ( vector2 a, vector2 b ) {

		return a.x < b.x || ( a.x == b.x && a.y < b.y );

	} );

	int32_t kept = 0;

	for ( int32_t i = 0; i < sorted.count ( ); i++ )
		if ( kept == 0 || !( sorted [ kept - 1 ] == sorted [ i ] ) )
			sorted [ kept++ ] = sorted [ i ];

	sorted.cut ( kept );

	if ( kept < 3 ) {

		out = sorted;

		return out.count ( );

	}

	int32_t made = 0;

	out.resize ( kept * 2 );

	for ( int32_t i = 0; i < kept; i++ ) {

		while ( made >= 2 && polygon_cross ( out [ made - 2 ], out [ made - 1 ], sorted [ i ] ) <= 0.0f )
			made--;

		out [ made++ ] = sorted [ i ];

	}

	int32_t lower = made + 1;

	for ( int32_t i = kept - 2; i >= 0; i-- ) {

		while ( made >= lower && polygon_cross ( out [ made - 2 ], out [ made - 1 ], sorted [ i ] ) <= 0.0f )
			made--;

		out [ made++ ] = sorted [ i ];

	}

	out.cut ( made - 1 );

	return out.count ( );

}

float stock::polygon_area ( const vector2* points, int32_t count ) {

	float twice = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		vector2 a = points [ i ];
		vector2 b = points [ ( i + 1 ) % count ];

		twice += a.x * b.y - b.x * a.y;

	}

	return twice * 0.5f;

}

stock::polygon_box stock::polygon_bounds ( const vector2* points, int32_t count ) {

	polygon_box made;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( i == 0 ) {

			made.low_x = points [ i ].x;
			made.high_x = points [ i ].x;
			made.low_y = points [ i ].y;
			made.high_y = points [ i ].y;

			continue;

		}

		made.low_x = min ( made.low_x, points [ i ].x );
		made.high_x = max ( made.high_x, points [ i ].x );
		made.low_y = min ( made.low_y, points [ i ].y );
		made.high_y = max ( made.high_y, points [ i ].y );

	}

	return made;

}

bool stock::polygon_holds ( const vector2* points, int32_t count, vector2 at ) {

	bool inside = false;

	for ( int32_t i = 0; i < count; i++ ) {

		vector2 a = points [ i ];
		vector2 b = points [ ( i + 1 ) % count ];

		if ( ( a.y > at.y ) != ( b.y > at.y ) && at.x < a.x + ( b.x - a.x ) * ( ( at.y - a.y ) / ( b.y - a.y ) ) )
			inside = !inside;

	}

	return inside;

}

bool stock::polygon_is_box ( const vector2* points, int32_t count, float slack, polygon_box& out ) {

	if ( !points || count < 4 )
		return false;

	out = polygon_bounds ( points, count );

	for ( int32_t i = 0; i < count; i++ ) {

		bool side = abs ( points [ i ].x - out.low_x ) <= slack || abs ( points [ i ].x - out.high_x ) <= slack;
		bool level = abs ( points [ i ].y - out.low_y ) <= slack || abs ( points [ i ].y - out.high_y ) <= slack;

		if ( !side || !level )
			return false;

	}

	float wide = out.high_x - out.low_x;
	float tall = out.high_y - out.low_y;

	return abs ( abs ( polygon_area ( points, count ) ) - wide * tall ) <= slack * ( wide + tall ) * 2.0f;

}

bool stock::polygon_span ( const vector2* points, int32_t count, float x, float& low, float& high ) {

	bool found = false;

	for ( int32_t i = 0; i < count; i++ ) {

		vector2 a = points [ i ];
		vector2 b = points [ ( i + 1 ) % count ];
		float least = min ( a.x, b.x );
		float most = max ( a.x, b.x );

		if ( x < least || x > most )
			continue;

		float ys [ 2 ] = { a.y, b.y };
		int32_t used = 2;

		if ( a.x != b.x ) {

			ys [ 0 ] = a.y + ( b.y - a.y ) * ( ( x - a.x ) / ( b.x - a.x ) );
			used = 1;

		}

		for ( int32_t k = 0; k < used; k++ ) {

			low = found ? min ( low, ys [ k ] ) : ys [ k ];
			high = found ? max ( high, ys [ k ] ) : ys [ k ];
			found = true;

		}

	}

	return found;

}

void stock::polygon_weld ( list < float >& values, float weld ) {

	sort_stable ( values, [ ] ( float a, float b ) {

		return a < b;

	} );

	int32_t kept = 0;

	for ( int32_t i = 0; i < values.count ( ); i++ )
		if ( kept == 0 || values [ i ] - values [ kept - 1 ] > weld )
			values [ kept++ ] = values [ i ];

	values.cut ( kept );

}

int32_t stock::polygon_slot ( const list < float >& values, float value ) {

	int32_t low = 0;
	int32_t high = values.count ( ) - 1;
	int32_t found = 0;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( values [ middle ] <= value ) {

			found = middle;
			low = middle + 1;

		} else {

			high = middle - 1;

		}

	}

	return found;

}

bool stock::polygon_boxes_touch ( const polygon_box& a, const polygon_box& b, float weld ) {

	return a.low_x <= b.high_x + weld && b.low_x <= a.high_x + weld && a.low_y <= b.high_y + weld && b.low_y <= a.high_y + weld;

}

void stock::polygon_union ( const list < polygon_box >& boxes, float weld, list < polygon_box >& out ) {

	int32_t count = boxes.count ( );
	list < int32_t > order;
	list < int32_t > root;

	out.clear ( );
	order.resize ( count );
	root.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {

		order [ i ] = i;
		root [ i ] = i;

	}

	sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

		return boxes [ a ].low_x < boxes [ b ].low_x;

	} );

	auto top = [ & ] ( int32_t at ) {

		while ( root [ at ] != at )
			at = root [ at ];

		return at;

	};

	for ( int32_t a = 0; a < count; a++ ) {

		const polygon_box& one = boxes [ order [ a ] ];

		for ( int32_t b = a + 1; b < count; b++ ) {

			const polygon_box& other = boxes [ order [ b ] ];

			if ( other.low_x > one.high_x + weld )
				break;

			if ( !polygon_boxes_touch ( one, other, weld ) )
				continue;

			int32_t first = top ( order [ a ] );
			int32_t second = top ( order [ b ] );

			if ( first != second )
				root [ max ( first, second ) ] = min ( first, second );

		}

	}

	list < int32_t > grouped;
	list < int32_t > members;

	grouped.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {

		root [ i ] = top ( i );
		grouped [ i ] = i;

	}

	sort_stable ( grouped, [ & ] ( int32_t a, int32_t b ) {

		return root [ a ] < root [ b ];

	} );

	for ( int32_t i = 0; i < count; ) {

		int32_t group = root [ grouped [ i ] ];

		members.clear ( );

		while ( i < count && root [ grouped [ i ] ] == group )
			members.push ( grouped [ i++ ] );

		polygon_union_group ( boxes, members, weld, out );

	}

}

void stock::polygon_union_group ( const list < polygon_box >& boxes, const list < int32_t >& members, float weld, list < polygon_box >& out ) {

	list < float > xs;
	list < float > ys;

	for ( int32_t m : members ) {

		xs.push ( boxes [ m ].low_x );
		xs.push ( boxes [ m ].high_x );
		ys.push ( boxes [ m ].low_y );
		ys.push ( boxes [ m ].high_y );

	}

	polygon_weld ( xs, weld );
	polygon_weld ( ys, weld );

	int32_t across = xs.count ( ) - 1;
	int32_t down = ys.count ( ) - 1;

	if ( across <= 0 || down <= 0 )
		return;

	list < uint8_t > covered;
	list < uint8_t > claimed;

	covered.fill ( across * down, 0 );
	claimed.fill ( across * down, 0 );

	for ( int32_t m : members ) {

		int32_t x0 = polygon_slot ( xs, boxes [ m ].low_x );
		int32_t x1 = polygon_slot ( xs, boxes [ m ].high_x );
		int32_t y0 = polygon_slot ( ys, boxes [ m ].low_y );
		int32_t y1 = polygon_slot ( ys, boxes [ m ].high_y );

		for ( int32_t y = y0; y < y1; y++ )
			for ( int32_t x = x0; x < x1; x++ )
				covered [ y * across + x ] = 1;

	}

	auto open = [ & ] ( int32_t x, int32_t y ) {

		return covered [ y * across + x ] != 0 && claimed [ y * across + x ] == 0;

	};

	for ( int32_t y = down - 1; y >= 0; y-- ) {

		for ( int32_t x = 0; x < across; x++ ) {

			if ( !open ( x, y ) )
				continue;

			int32_t wide = 1;

			while ( x + wide < across && open ( x + wide, y ) )
				wide++;

			int32_t deep = 1;
			bool grows = true;

			while ( grows && y - deep >= 0 ) {

				for ( int32_t i = 0; i < wide && grows; i++ )
					grows = open ( x + i, y - deep );

				if ( grows )
					deep++;

			}

			for ( int32_t row = y - deep + 1; row <= y; row++ )
				for ( int32_t i = 0; i < wide; i++ )
					claimed [ row * across + x + i ] = 1;

			polygon_box made;

			made.low_x = xs [ x ];
			made.high_x = xs [ x + wide ];
			made.low_y = ys [ y - deep + 1 ];
			made.high_y = ys [ y + 1 ];
			out.push ( made );

		}

	}

}