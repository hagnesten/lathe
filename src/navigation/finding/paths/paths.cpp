#include "navigation/finding/paths/paths.h"
#include "navigation/meshes/queries/queries.h"
#include "stock/math/scalar/scalar.h"

float navigation::paths_cost_of ( const mesh_view& in, const float* costs, int32_t polygon ) {

	if ( polygon < 0 || polygon >= in.polygon_count )
		return MESH_BLOCKED;

	const float* table = costs ? costs : in.costs;
	float cost = table ? table [ in.polygons [ polygon ].area ] : 1.0f;

	return cost > 0.0f ? cost : MESH_BLOCKED;

}

float navigation::paths_least_cost ( const mesh_view& in, const float* costs ) {

	const float* table = costs ? costs : in.costs;
	float least = 0.0f;

	for ( int32_t i = 0; table && i < SOURCES_AREAS; i++ )
		if ( table [ i ] > 0.0f && ( least == 0.0f || table [ i ] < least ) )
			least = table [ i ];

	return least > 0.0f ? least : 1.0f;

}

bool navigation::paths_corridor ( const mesh_view& in, path_search& search, int32_t start, stock::vector3 from, int32_t end, stock::vector3 to, const float* costs, stock::list < int32_t >& out, float& cost, const uint8_t* rooms ) {

	out.clear ( );
	cost = 0.0f;

	if ( start < 0 || end < 0 || start >= in.polygon_count || end >= in.polygon_count || paths_cost_of ( in, costs, end ) <= 0.0f )
		return false;

	float least = paths_least_cost ( in, costs );
	float start_cost = paths_cost_of ( in, costs, start );

	if ( start_cost <= 0.0f )
		start_cost = least;

	if ( start == end ) {

		out.push ( start );
		cost = stock::length ( to - from ) * start_cost;

		return true;

	}

	if ( search.nodes.count ( ) < in.polygon_count )
		search.nodes.resize ( in.polygon_count );

	search.stamp++;

	if ( search.stamp == 0 ) {

		for ( path_node& one : search.nodes )
			one.stamp = 0;

		search.stamp = 1;

	}

	auto before = [ ] ( const path_open& a, const path_open& b ) {

		return a.total < b.total || ( a.total == b.total && a.polygon < b.polygon );

	};

	path_node& first = search.nodes [ start ];

	first.cost = 0.0f;
	first.total = stock::length ( to - from ) * least;
	first.parent = PATHS_NONE;
	first.stamp = search.stamp;
	first.closed = false;
	first.at = from;
	search.open.clear ( );
	search.open.push ( path_open { first.total, start }, before );

	bool found = false;

	while ( !search.open.empty ( ) ) {

		path_open top = search.open.pop ( before );
		path_node& here = search.nodes [ top.polygon ];

		if ( here.closed || top.total > here.total )
			continue;

		if ( top.polygon == end ) {

			found = true;

			break;

		}

		here.closed = true;

		float own = top.polygon == start ? start_cost : paths_cost_of ( in, costs, top.polygon );
		const mesh_polygon& one = in.polygons [ top.polygon ];

		for ( int32_t l = 0; l < one.links_count; l++ ) {

			const mesh_link& link = in.links [ one.links_first + l ];
			int32_t next = link.to;

			if ( next < 0 || next >= in.polygon_count || ( rooms && in.polygons [ next ].room >= 0 && !rooms [ in.polygons [ next ].room ] ) )
				continue;

			float next_cost = paths_cost_of ( in, costs, next );

			if ( next_cost <= 0.0f )
				continue;

			stock::vector3 middle = ( link.left + link.right ) * 0.5f;
			float reached = here.cost + stock::length ( middle - here.at ) * own;
			float total = 0.0f;

			if ( next == end ) {

				reached += stock::length ( to - middle ) * next_cost;
				total = reached;

			} else {

				total = reached + stock::length ( to - middle ) * least;

			}

			path_node& there = search.nodes [ next ];

			if ( there.stamp == search.stamp && reached >= there.cost )
				continue;

			there.cost = reached;
			there.total = total;
			there.parent = top.polygon;
			there.stamp = search.stamp;
			there.closed = false;
			there.at = middle;
			search.open.push ( path_open { total, next }, before );

		}

	}

	if ( !found )
		return false;

	cost = search.nodes [ end ].cost;

	for ( int32_t at = end; at != PATHS_NONE; at = search.nodes [ at ].parent ) {

		out.push ( at );

		if ( out.count ( ) > in.polygon_count )
			break;

	}

	for ( int32_t i = 0, j = out.count ( ) - 1; i < j; i++, j-- )
		stock::swap ( out [ i ], out [ j ] );

	return true;

}

bool navigation::paths_portal ( const mesh_view& in, int32_t from, int32_t to, stock::vector3& left, stock::vector3& right ) {

	if ( from < 0 || from >= in.polygon_count )
		return false;

	const mesh_polygon& one = in.polygons [ from ];

	for ( int32_t l = 0; l < one.links_count; l++ ) {

		const mesh_link& link = in.links [ one.links_first + l ];

		if ( link.to != to )
			continue;

		left = link.left;
		right = link.right;

		return true;

	}

	return false;

}

bool navigation::paths_same ( stock::vector3 a, stock::vector3 b ) {

	return stock::abs ( a.x - b.x ) < PATHS_SAME && stock::abs ( a.z - b.z ) < PATHS_SAME;

}

bool navigation::paths_on_portal ( stock::vector3 point, stock::vector3 left, stock::vector3 right ) {

	float dx = right.x - left.x;
	float dz = right.z - left.z;
	float span = dx * dx + dz * dz;

	if ( !( span > 0.0f ) )
		return false;

	float along = ( ( point.x - left.x ) * dx + ( point.z - left.z ) * dz ) / span;

	if ( along < 0.0f || along > 1.0f )
		return false;

	float off_x = left.x + dx * along - point.x;
	float off_z = left.z + dz * along - point.z;

	return off_x * off_x + off_z * off_z <= PATHS_ON * PATHS_ON;

}

void navigation::paths_pull ( const mesh_view& in, stock::vector3 from, stock::vector3 to, const stock::list < int32_t >& corridor, stock::list < stock::vector3 >& out ) {

	stock::list < stock::vector3 > lefts;
	stock::list < stock::vector3 > rights;

	out.clear ( );
	lefts.push ( from );
	rights.push ( from );

	for ( int32_t i = 0; i + 1 < corridor.count ( ); i++ ) {

		stock::vector3 left;
		stock::vector3 right;

		if ( !paths_portal ( in, corridor [ i ], corridor [ i + 1 ], left, right ) )
			continue;

		lefts.push ( left );
		rights.push ( right );

	}

	lefts.push ( to );
	rights.push ( to );
	out.push ( from );

	stock::vector3 apex = from;
	stock::vector3 left = from;
	stock::vector3 right = from;
	int32_t left_at = 0;
	int32_t right_at = 0;

	auto corner = [ & ] ( stock::vector3 point ) {

		if ( !paths_same ( out.back ( ), point ) )
			out.push ( point );

	};

	for ( int32_t i = 1; i < lefts.count ( ); i++ ) {

		stock::vector3 next_left = lefts [ i ];
		stock::vector3 next_right = rights [ i ];

		if ( i + 1 < lefts.count ( ) && paths_same ( apex, left ) && paths_same ( apex, right ) && paths_on_portal ( apex, next_left, next_right ) )
			continue;

		if ( queries_side ( apex, right, next_right ) >= 0.0f ) {

			if ( paths_same ( apex, right ) || queries_side ( apex, left, next_right ) < 0.0f ) {

				right = next_right;
				right_at = i;

			} else {

				corner ( left );
				apex = left;
				right = apex;
				right_at = left_at;
				i = left_at;

				continue;

			}

		}

		if ( queries_side ( apex, left, next_left ) <= 0.0f ) {

			if ( paths_same ( apex, left ) || queries_side ( apex, right, next_left ) > 0.0f ) {

				left = next_left;
				left_at = i;

			} else {

				corner ( right );
				apex = right;
				left = apex;
				left_at = right_at;
				i = right_at;

				continue;

			}

		}

	}

	corner ( to );

}

bool navigation::paths_find ( const mesh_view& in, path_search& search, stock::vector3 from, stock::vector3 to, stock::vector3 reach, const float* costs, path_result& out ) {

	closest_hit start;
	closest_hit end;

	out.found = false;
	out.cost = 0.0f;
	out.corridor.clear ( );
	out.corners.clear ( );

	if ( !queries_closest ( in, from, reach, nullptr, start ) || !queries_closest ( in, to, reach, costs, end ) )
		return false;

	out.start = start.polygon;
	out.end = end.polygon;
	out.from = start.point;
	out.to = end.point;

	if ( !paths_corridor ( in, search, start.polygon, start.point, end.polygon, end.point, costs, out.corridor, out.cost ) )
		return false;

	paths_pull ( in, start.point, end.point, out.corridor, out.corners );
	out.found = true;

	return true;

}

float navigation::paths_length ( const stock::list < stock::vector3 >& corners ) {

	float total = 0.0f;

	for ( int32_t i = 0; i + 1 < corners.count ( ); i++ )
		total += stock::length ( corners [ i + 1 ] - corners [ i ] );

	return total;

}