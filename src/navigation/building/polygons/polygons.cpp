#include "navigation/building/polygons/polygons.h"
#include "navigation/building/regions/regions.h"
#include "stock/math/scalar/scalar.h"

int64_t navigation::polygons_area2 ( const outline_point& a, const outline_point& b, const outline_point& c ) {

	return static_cast < int64_t > ( b.x - a.x ) * ( c.z - a.z ) - static_cast < int64_t > ( c.x - a.x ) * ( b.z - a.z );

}

bool navigation::polygons_left ( const outline_point& a, const outline_point& b, const outline_point& c ) {

	return polygons_area2 ( a, b, c ) > 0;

}

bool navigation::polygons_left_on ( const outline_point& a, const outline_point& b, const outline_point& c ) {

	return polygons_area2 ( a, b, c ) >= 0;

}

bool navigation::polygons_same ( const outline_point& a, const outline_point& b ) {

	return a.x == b.x && a.z == b.z;

}

bool navigation::polygons_between ( const outline_point& a, const outline_point& b, const outline_point& c ) {

	if ( polygons_area2 ( a, b, c ) != 0 )
		return false;

	if ( a.x != b.x )
		return ( a.x <= c.x && c.x <= b.x ) || ( a.x >= c.x && c.x >= b.x );

	return ( a.z <= c.z && c.z <= b.z ) || ( a.z >= c.z && c.z >= b.z );

}

bool navigation::polygons_crossing ( const outline_point& a, const outline_point& b, const outline_point& c, const outline_point& d ) {

	int64_t abc = polygons_area2 ( a, b, c );
	int64_t abd = polygons_area2 ( a, b, d );
	int64_t cda = polygons_area2 ( c, d, a );
	int64_t cdb = polygons_area2 ( c, d, b );

	if ( abc != 0 && abd != 0 && cda != 0 && cdb != 0 )
		return ( ( abc > 0 ) != ( abd > 0 ) ) && ( ( cda > 0 ) != ( cdb > 0 ) );

	return polygons_between ( a, b, c ) || polygons_between ( a, b, d ) || polygons_between ( c, d, a ) || polygons_between ( c, d, b );

}

bool navigation::polygons_clear_of_edges ( const stock::list < outline_point >& points, const stock::list < int32_t >& order, int32_t i, int32_t j ) {

	int32_t count = order.count ( );
	const outline_point& a = points [ order [ i ] ];
	const outline_point& b = points [ order [ j ] ];

	for ( int32_t k = 0; k < count; k++ ) {

		int32_t after = ( k + 1 ) % count;

		if ( k == i || after == i || k == j || after == j )
			continue;

		const outline_point& c = points [ order [ k ] ];
		const outline_point& d = points [ order [ after ] ];

		if ( polygons_same ( a, c ) || polygons_same ( a, d ) || polygons_same ( b, c ) || polygons_same ( b, d ) )
			continue;

		if ( polygons_crossing ( a, b, c, d ) )
			return false;

	}

	return true;

}

bool navigation::polygons_in_cone ( const stock::list < outline_point >& points, const stock::list < int32_t >& order, int32_t i, int32_t j ) {

	int32_t count = order.count ( );
	const outline_point& a = points [ order [ i ] ];
	const outline_point& b = points [ order [ j ] ];
	const outline_point& before = points [ order [ ( i + count - 1 ) % count ] ];
	const outline_point& after = points [ order [ ( i + 1 ) % count ] ];

	if ( polygons_left_on ( before, a, after ) )
		return polygons_left ( a, b, before ) && polygons_left ( b, a, after );

	return !( polygons_left_on ( a, b, after ) && polygons_left_on ( b, a, before ) );

}

bool navigation::polygons_ear ( const stock::list < outline_point >& points, const stock::list < int32_t >& order, int32_t tip ) {

	int32_t count = order.count ( );
	int32_t before = ( tip + count - 1 ) % count;
	int32_t after = ( tip + 1 ) % count;

	if ( !polygons_left ( points [ order [ before ] ], points [ order [ tip ] ], points [ order [ after ] ] ) )
		return false;

	return polygons_in_cone ( points, order, before, after ) && polygons_clear_of_edges ( points, order, before, after );

}

bool navigation::polygons_triangulate ( const stock::list < outline_point >& points, stock::list < int32_t >& triangles ) {

	stock::list < int32_t > order;
	stock::list < uint8_t > ears;

	triangles.clear ( );

	for ( int32_t i = 0; i < points.count ( ); i++ )
		order.push ( i );

	for ( int32_t i = 0; i < order.count ( ); i++ )
		ears.push ( polygons_ear ( points, order, i ) ? 1 : 0 );

	bool fresh = false;

	while ( order.count ( ) > 3 ) {

		int32_t count = order.count ( );
		int32_t best = -1;
		int64_t shortest = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( !ears [ i ] )
				continue;

			const outline_point& before = points [ order [ ( i + count - 1 ) % count ] ];
			const outline_point& after = points [ order [ ( i + 1 ) % count ] ];
			int64_t dx = after.x - before.x;
			int64_t dz = after.z - before.z;
			int64_t length = dx * dx + dz * dz;

			if ( best < 0 || length < shortest ) {

				best = i;
				shortest = length;

			}

		}

		if ( best < 0 ) {

			if ( fresh )
				return false;

			for ( int32_t i = 0; i < count; i++ )
				ears [ i ] = polygons_ear ( points, order, i ) ? 1 : 0;

			fresh = true;

			continue;

		}

		fresh = false;
		triangles.push ( order [ ( best + count - 1 ) % count ] );
		triangles.push ( order [ best ] );
		triangles.push ( order [ ( best + 1 ) % count ] );
		order.remove ( best );
		ears.remove ( best );
		count--;

		int32_t before = ( best + count - 1 ) % count;
		int32_t after = best % count;

		ears [ before ] = polygons_ear ( points, order, before ) ? 1 : 0;
		ears [ after ] = polygons_ear ( points, order, after ) ? 1 : 0;

	}

	if ( order.count ( ) == 3 && polygons_left ( points [ order [ 0 ] ], points [ order [ 1 ] ], points [ order [ 2 ] ] ) ) {

		triangles.push ( order [ 0 ] );
		triangles.push ( order [ 1 ] );
		triangles.push ( order [ 2 ] );

	}

	return true;

}

int64_t navigation::polygons_merge_value ( const stock::list < outline_point >& points, const polygon_shape& a, const polygon_shape& b, int32_t sides_most, int32_t& edge_a, int32_t& edge_b ) {

	edge_a = -1;
	edge_b = -1;

	if ( a.count + b.count - 2 > sides_most )
		return -1;

	for ( int32_t i = 0; i < a.count && edge_a < 0; i++ ) {

		int32_t from = a.corners [ i ];
		int32_t to = a.corners [ ( i + 1 ) % a.count ];

		for ( int32_t j = 0; j < b.count; j++ ) {

			if ( b.corners [ j ] == to && b.corners [ ( j + 1 ) % b.count ] == from ) {

				edge_a = i;
				edge_b = j;

				break;

			}

		}

	}

	if ( edge_a < 0 )
		return -1;

	const outline_point& a_before = points [ a.corners [ ( edge_a + a.count - 1 ) % a.count ] ];
	const outline_point& a_tip = points [ a.corners [ edge_a ] ];
	const outline_point& b_after = points [ b.corners [ ( edge_b + 2 ) % b.count ] ];

	if ( !polygons_left ( a_before, a_tip, b_after ) )
		return -1;

	const outline_point& b_before = points [ b.corners [ ( edge_b + b.count - 1 ) % b.count ] ];
	const outline_point& b_tip = points [ b.corners [ edge_b ] ];
	const outline_point& a_after = points [ a.corners [ ( edge_a + 2 ) % a.count ] ];

	if ( !polygons_left ( b_before, b_tip, a_after ) )
		return -1;

	const outline_point& from = points [ a.corners [ edge_a ] ];
	const outline_point& to = points [ a.corners [ ( edge_a + 1 ) % a.count ] ];
	int64_t dx = to.x - from.x;
	int64_t dz = to.z - from.z;

	return dx * dx + dz * dz;

}

navigation::polygon_shape navigation::polygons_join ( const polygon_shape& a, const polygon_shape& b, int32_t edge_a, int32_t edge_b ) {

	polygon_shape made;

	for ( int32_t i = 0; i < a.count - 1; i++ )
		made.corners [ made.count++ ] = a.corners [ ( edge_a + 1 + i ) % a.count ];

	for ( int32_t i = 0; i < b.count - 1; i++ )
		made.corners [ made.count++ ] = b.corners [ ( edge_b + 1 + i ) % b.count ];

	return made;

}

void navigation::polygons_merge ( const stock::list < outline_point >& points, const stock::list < int32_t >& triangles, int32_t sides_most, stock::list < polygon_shape >& out ) {

	out.clear ( );

	for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

		polygon_shape made;

		made.count = 3;

		for ( int32_t k = 0; k < 3; k++ )
			made.corners [ k ] = triangles [ t + k ];

		out.push ( made );

	}

	if ( sides_most <= 3 )
		return;

	while ( true ) {

		int64_t best = -1;
		int32_t best_a = -1;
		int32_t best_b = -1;
		int32_t best_edge_a = -1;
		int32_t best_edge_b = -1;

		for ( int32_t a = 0; a < out.count ( ); a++ ) {

			for ( int32_t b = a + 1; b < out.count ( ); b++ ) {

				int32_t edge_a = -1;
				int32_t edge_b = -1;
				int64_t value = polygons_merge_value ( points, out [ a ], out [ b ], sides_most, edge_a, edge_b );

				if ( value > best ) {

					best = value;
					best_a = a;
					best_b = b;
					best_edge_a = edge_a;
					best_edge_b = edge_b;

				}

			}

		}

		if ( best < 0 )
			return;

		out [ best_a ] = polygons_join ( out [ best_a ], out [ best_b ], best_edge_a, best_edge_b );
		out.remove ( best_b );

	}

}

int32_t navigation::polygons_point ( polygon_set& set, stock::table < uint64_t, int32_t >& found, int32_t x, int32_t y, int32_t z, float top ) {

	uint64_t key = ( static_cast < uint64_t > ( static_cast < uint32_t > ( x ) ) << 32 ) | static_cast < uint64_t > ( static_cast < uint32_t > ( z ) );
	int32_t* first = found.find ( key );

	for ( int32_t at = first ? *first : POLYGONS_NONE; at != POLYGONS_NONE; at = set.points [ at ].next_same )
		if ( stock::abs ( set.points [ at ].y - y ) <= POLYGONS_CLIMB_MERGE )
			return at;

	polygon_point made;

	made.x = x;
	made.y = y;
	made.z = z;
	made.top = top;
	made.next_same = first ? *first : POLYGONS_NONE;
	set.points.push ( made );
	found.set ( key, set.points.count ( ) - 1 );

	return set.points.count ( ) - 1;

}

void navigation::polygons_cells ( const open_field& field, stock::list < polygon_cell >& cells, stock::list < int32_t >& firsts ) {

	stock::list < polygon_cell > found;
	int32_t most = 0;

	for ( int32_t z = 0; z < field.depth; z++ ) {

		for ( int32_t x = 0; x < field.width; x++ ) {

			int32_t column = x + z * field.width;

			for ( int32_t i = field.firsts [ column ]; i < field.firsts [ column ] + field.counts [ column ]; i++ ) {

				const open_span& one = field.spans [ i ];

				if ( one.region == REGIONS_NONE || ( one.region & REGIONS_BORDER ) != 0 )
					continue;

				polygon_cell made;

				made.x = field.cell_x + x;
				made.z = field.cell_z + z;
				made.top = one.top;
				made.region = one.region;
				found.push ( made );
				most = stock::max ( most, static_cast < int32_t > ( one.region ) );

			}

		}

	}

	firsts.fill ( most + 2, 0 );

	for ( const polygon_cell& one : found )
		firsts [ one.region + 1 ]++;

	for ( int32_t r = 1; r < firsts.count ( ); r++ )
		firsts [ r ] += firsts [ r - 1 ];

	stock::list < int32_t > placed = firsts;

	cells.resize ( found.count ( ) );

	for ( const polygon_cell& one : found )
		cells [ placed [ one.region ]++ ] = one;

}

float navigation::polygons_plane_at ( const float* plane, float u, float v ) {

	return plane [ 2 ] + plane [ 0 ] * u + plane [ 1 ] * v;

}

void navigation::polygons_fit ( const stock::list < stock::vector3 >& points, float* plane ) {

	double s = 0.0;
	double su = 0.0;
	double sv = 0.0;
	double suu = 0.0;
	double svv = 0.0;
	double suv = 0.0;
	double sy = 0.0;
	double suy = 0.0;
	double svy = 0.0;

	for ( const stock::vector3& one : points ) {

		double u = one.x;
		double v = one.z;
		double y = one.y;

		s += 1.0;
		su += u;
		sv += v;
		suu += u * u;
		svv += v * v;
		suv += u * v;
		sy += y;
		suy += u * y;
		svy += v * y;

	}

	plane [ 0 ] = 0.0f;
	plane [ 1 ] = 0.0f;
	plane [ 2 ] = s > 0.0 ? static_cast < float > ( sy / s ) : 0.0f;

	auto determinant = [ ] ( double a, double b, double c, double d, double e, double f, double g, double h, double i ) {

		return a * ( e * i - f * h ) - b * ( d * i - f * g ) + c * ( d * h - e * g );

	};

	double whole = determinant ( suu, suv, su, suv, svv, sv, su, sv, s );
	double scale = suu * svv * s + 1.0;

	if ( !( stock::abs ( whole ) > 1.0e-9 * scale ) )
		return;

	plane [ 0 ] = static_cast < float > ( determinant ( suy, suv, su, svy, svv, sv, sy, sv, s ) / whole );
	plane [ 1 ] = static_cast < float > ( determinant ( suu, suy, su, suv, svy, sv, su, sy, s ) / whole );
	plane [ 2 ] = static_cast < float > ( determinant ( suu, suv, suy, suv, svv, svy, su, sv, sy ) / whole );

}

void navigation::polygons_detail ( polygon_set& set, int32_t polygon, const polygon_cell* cells, int32_t count, stock::list < uint8_t >& taken, float tolerance ) {

	tile_polygon& one = set.polygons [ polygon ];
	const polygon_point base = set.points [ one.corners [ 0 ] ];
	stock::list < polygon_sample > found;
	stock::list < stock::vector3 > fit;

	for ( int32_t k = 0; k < count; k++ ) {

		if ( taken [ k ] )
			continue;

		const polygon_cell& cell = cells [ k ];
		int64_t px = static_cast < int64_t > ( cell.x ) * 2 + 1;
		int64_t pz = static_cast < int64_t > ( cell.z ) * 2 + 1;
		bool inside = true;

		for ( int32_t e = 0; e < one.count && inside; e++ ) {

			const polygon_point& a = set.points [ one.corners [ e ] ];
			const polygon_point& b = set.points [ one.corners [ ( e + 1 ) % one.count ] ];
			int64_t ax = static_cast < int64_t > ( a.x ) * 2;
			int64_t az = static_cast < int64_t > ( a.z ) * 2;
			int64_t bx = static_cast < int64_t > ( b.x ) * 2;
			int64_t bz = static_cast < int64_t > ( b.z ) * 2;

			inside = ( bx - ax ) * ( pz - az ) - ( px - ax ) * ( bz - az ) >= 0;

		}

		if ( !inside )
			continue;

		polygon_sample made;

		taken [ k ] = 1;
		made.x = cell.x;
		made.z = cell.z;
		made.y = cell.top;
		found.push ( made );
		fit.push ( { static_cast < float > ( cell.x - base.x ) + 0.5f, cell.top, static_cast < float > ( cell.z - base.z ) + 0.5f } );

	}

	if ( found.count ( ) < 3 )
		for ( int32_t k = 0; k < one.count; k++ )
			fit.push ( { static_cast < float > ( set.points [ one.corners [ k ] ].x - base.x ), set.points [ one.corners [ k ] ].top, static_cast < float > ( set.points [ one.corners [ k ] ].z - base.z ) } );

	polygons_fit ( fit, one.plane );

	float most = 0.0f;

	for ( const polygon_sample& sample : found )
		most = stock::max ( most, stock::abs ( sample.y - polygons_plane_at ( one.plane, static_cast < float > ( sample.x - base.x ) + 0.5f, static_cast < float > ( sample.z - base.z ) + 0.5f ) ) );

	one.detail_first = set.samples.count ( );
	one.detail_count = 0;

	if ( most <= tolerance )
		return;

	one.detail_count = found.count ( );
	set.samples.add ( found.data ( ), found.count ( ) );

}

void navigation::polygons_build ( const open_field& field, const stock::list < outline >& outlines, int32_t sides_most, polygon_set& out ) {

	stock::table < uint64_t, int32_t > found;
	stock::list < outline_point > points;
	stock::list < int32_t > triangles;
	stock::list < polygon_shape > shapes;
	stock::list < int32_t > mapped;
	stock::list < polygon_cell > cells;
	stock::list < int32_t > firsts;
	stock::list < uint8_t > taken;
	int32_t most = stock::clamp ( sides_most, 3, POLYGONS_SIDES );

	out.points.clear ( );
	out.polygons.clear ( );
	out.samples.clear ( );
	polygons_cells ( field, cells, firsts );

	for ( const outline& one : outlines ) {

		int32_t first_polygon = out.polygons.count ( );

		points = one.points;

		if ( outlines_area ( points ) < 0 )
			for ( int32_t i = 0, j = points.count ( ) - 1; i < j; i++, j-- )
				stock::swap ( points [ i ], points [ j ] );

		polygons_triangulate ( points, triangles );
		polygons_merge ( points, triangles, most, shapes );
		mapped.clear ( );

		for ( const outline_point& point : points )
			mapped.push ( polygons_point ( out, found, field.cell_x + point.x, point.y, field.cell_z + point.z, point.top ) );

		for ( const polygon_shape& shape : shapes ) {

			tile_polygon made;

			made.area = one.area;

			for ( int32_t k = 0; k < shape.count; k++ ) {

				int32_t corner = mapped [ shape.corners [ k ] ];

				if ( made.count > 0 && made.corners [ made.count - 1 ] == corner )
					continue;

				made.corners [ made.count++ ] = corner;

			}

			if ( made.count > 1 && made.corners [ made.count - 1 ] == made.corners [ 0 ] )
				made.count--;

			if ( made.count >= 3 )
				out.polygons.push ( made );

		}

		bool known = one.region >= 0 && one.region + 1 < firsts.count ( );
		int32_t cell_first = known ? firsts [ one.region ] : 0;
		int32_t cell_count = known ? firsts [ one.region + 1 ] - cell_first : 0;

		taken.fill ( cell_count, 0 );

		for ( int32_t p = first_polygon; p < out.polygons.count ( ); p++ )
			polygons_detail ( out, p, cells.data ( ) + cell_first, cell_count, taken, field.cell_height * POLYGONS_FLAT_SHARE );

	}

	polygons_link ( out, field.cell_x + field.border, field.cell_z + field.depth - field.border, field.cell_x + field.width - field.border, field.cell_z + field.border );

}

int32_t navigation::polygons_side_of ( const polygon_point& a, const polygon_point& b, int32_t x_least, int32_t z_most, int32_t x_most, int32_t z_least ) {

	if ( a.x == x_least && b.x == x_least )
		return 0;

	if ( a.z == z_most && b.z == z_most )
		return 1;

	if ( a.x == x_most && b.x == x_most )
		return 2;

	if ( a.z == z_least && b.z == z_least )
		return 3;

	return -1;

}

void navigation::polygons_link ( polygon_set& set, int32_t x_least, int32_t z_most, int32_t x_most, int32_t z_least ) {

	stock::table < uint64_t, int32_t > first_edge;
	stock::list < int32_t > edge_polygon;
	stock::list < int32_t > edge_side;
	stock::list < int32_t > edge_next;

	for ( int32_t p = 0; p < set.polygons.count ( ); p++ ) {

		tile_polygon& one = set.polygons [ p ];

		for ( int32_t e = 0; e < one.count; e++ ) {

			int32_t from = one.corners [ e ];
			int32_t to = one.corners [ ( e + 1 ) % one.count ];
			int32_t side = polygons_side_of ( set.points [ from ], set.points [ to ], x_least, z_most, x_most, z_least );

			one.neighbors [ e ] = POLYGONS_NONE;

			if ( side >= 0 ) {

				one.neighbors [ e ] = POLYGONS_EDGE_SIDE - side;

				continue;

			}

			uint64_t key = ( static_cast < uint64_t > ( stock::min ( from, to ) ) << 32 ) | static_cast < uint64_t > ( stock::max ( from, to ) );
			int32_t* head = first_edge.find ( key );
			bool joined = false;

			for ( int32_t at = head ? *head : -1; at >= 0 && !joined; at = edge_next [ at ] ) {

				tile_polygon& other = set.polygons [ edge_polygon [ at ] ];
				int32_t other_edge = edge_side [ at ];

				if ( other.neighbors [ other_edge ] != POLYGONS_NONE || other.corners [ other_edge ] != to || other.corners [ ( other_edge + 1 ) % other.count ] != from )
					continue;

				other.neighbors [ other_edge ] = p;
				one.neighbors [ e ] = edge_polygon [ at ];
				joined = true;

			}

			if ( joined )
				continue;

			edge_polygon.push ( p );
			edge_side.push ( e );
			edge_next.push ( head ? *head : -1 );
			first_edge.set ( key, edge_polygon.count ( ) - 1 );

		}

	}

}