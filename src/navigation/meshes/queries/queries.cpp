#include "navigation/meshes/queries/queries.h"
#include "stock/math/scalar/scalar.h"

float navigation::queries_side ( stock::vector3 a, stock::vector3 b, stock::vector3 c ) {

	return ( b.x - a.x ) * ( c.z - a.z ) - ( c.x - a.x ) * ( b.z - a.z );

}

stock::vector3 navigation::queries_corner ( const mesh_view& in, int32_t polygon, int32_t index ) {

	return in.points [ in.corners [ in.polygons [ polygon ].first + index ] ];

}

bool navigation::queries_inside ( const mesh_view& in, int32_t polygon, stock::vector3 point ) {

	const mesh_polygon& one = in.polygons [ polygon ];

	if ( one.kind != MESH_POLYGON_GROUND || one.count < 3 )
		return false;

	for ( int32_t i = 0; i < one.count; i++ ) {

		stock::vector3 a = queries_corner ( in, polygon, i );
		stock::vector3 b = queries_corner ( in, polygon, ( i + 1 ) % one.count );
		float dx = b.x - a.x;
		float dz = b.z - a.z;
		float length = stock::sqrt ( dx * dx + dz * dz );

		if ( queries_side ( a, b, point ) < -QUERIES_EDGE_SLACK * length )
			return false;

	}

	return true;

}

stock::vector3 navigation::queries_on_segment ( stock::vector3 point, stock::vector3 from, stock::vector3 to ) {

	float dx = to.x - from.x;
	float dz = to.z - from.z;
	float length = dx * dx + dz * dz;
	float along = length > 0.0f ? stock::clamp ( ( ( point.x - from.x ) * dx + ( point.z - from.z ) * dz ) / length, 0.0f, 1.0f ) : 0.0f;

	return from + ( to - from ) * along;

}

int32_t navigation::queries_sample ( const mesh_view& in, const mesh_polygon& one, int32_t x, int32_t z ) {

	int32_t low = one.detail_first;
	int32_t high = one.detail_first + one.detail_count - 1;

	if ( !in.details || high >= in.detail_count )
		return QUERIES_NONE;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const polygon_sample& seen = in.details [ middle ];

		if ( seen.z == z && seen.x == x )
			return middle;

		if ( seen.z < z || ( seen.z == z && seen.x < x ) )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return QUERIES_NONE;

}

float navigation::queries_height ( const mesh_view& in, int32_t polygon, stock::vector3 point ) {

	const mesh_polygon& one = in.polygons [ polygon ];
	stock::vector3 base = queries_corner ( in, polygon, 0 );

	if ( one.kind != MESH_POLYGON_GROUND ) {

		stock::vector3 on = queries_on_segment ( point, base, queries_corner ( in, polygon, 1 ) );

		return on.y;

	}

	float size = in.settings.cell_size;
	float plane = polygons_plane_at ( one.plane, ( point.x - base.x ) / size, ( point.z - base.z ) / size );

	if ( one.detail_count <= 0 )
		return plane;

	float across = point.x / size - 0.5f;
	float along = point.z / size - 0.5f;
	int32_t x = stock::floor_to_int32 ( across );
	int32_t z = stock::floor_to_int32 ( along );
	float fx = across - static_cast < float > ( x );
	float fz = along - static_cast < float > ( z );
	const float weights [ 4 ] = { ( 1.0f - fx ) * ( 1.0f - fz ), fx * ( 1.0f - fz ), ( 1.0f - fx ) * fz, fx * fz };
	float total = 0.0f;
	float sum = 0.0f;

	for ( int32_t k = 0; k < 4; k++ ) {

		int32_t found = queries_sample ( in, one, x + ( k & 1 ), z + ( k >> 1 ) );

		if ( found == QUERIES_NONE )
			continue;

		total += weights [ k ];
		sum += weights [ k ] * in.details [ found ].y;

	}

	return total > QUERIES_WEIGHT_LEAST ? sum / total : queries_fan_height ( in, polygon, point );

}

float navigation::queries_fan_height ( const mesh_view& in, int32_t polygon, stock::vector3 point ) {

	const mesh_polygon& one = in.polygons [ polygon ];
	stock::vector3 a = queries_corner ( in, polygon, 0 );
	float best = -stock::float_most;
	float height = a.y;

	for ( int32_t i = 1; i + 1 < one.count; i++ ) {

		stock::vector3 b = queries_corner ( in, polygon, i );
		stock::vector3 c = queries_corner ( in, polygon, i + 1 );
		float area = queries_side ( a, b, c );

		if ( !( area > 0.0f ) )
			continue;

		float wa = queries_side ( b, c, point ) / area;
		float wb = queries_side ( c, a, point ) / area;
		float wc = queries_side ( a, b, point ) / area;
		float least = stock::min ( wa, stock::min ( wb, wc ) );

		if ( !( least > best ) )
			continue;

		best = least;
		wa = stock::max ( wa, 0.0f );
		wb = stock::max ( wb, 0.0f );
		wc = stock::max ( wc, 0.0f );

		float total = wa + wb + wc;

		height = total > 0.0f ? ( a.y * wa + b.y * wb + c.y * wc ) / total : a.y;

	}

	return height;

}

stock::vector3 navigation::queries_closest_on ( const mesh_view& in, int32_t polygon, stock::vector3 point, bool& inside ) {

	const mesh_polygon& one = in.polygons [ polygon ];

	inside = queries_inside ( in, polygon, point );

	if ( inside )
		return { point.x, queries_height ( in, polygon, point ), point.z };

	float best = stock::float_most;
	stock::vector3 found = queries_corner ( in, polygon, 0 );

	for ( int32_t i = 0; i < one.count; i++ ) {

		stock::vector3 on = queries_on_segment ( point, queries_corner ( in, polygon, i ), queries_corner ( in, polygon, ( i + 1 ) % one.count ) );
		float dx = on.x - point.x;
		float dz = on.z - point.z;
		float distance = dx * dx + dz * dz;

		if ( distance < best ) {

			best = distance;
			found = on;

		}

	}

	return found;

}

bool navigation::queries_passable ( const mesh_view& in, const float* costs, int32_t polygon ) {

	if ( polygon < 0 || polygon >= in.polygon_count )
		return false;

	const float* table = costs ? costs : in.costs;
	float cost = table ? table [ in.polygons [ polygon ].area ] : 1.0f;

	return cost > 0.0f;

}

int32_t navigation::queries_polygons_in_tiles ( const mesh_view& in, stock::vector3 least, stock::vector3 most, stock::list < int32_t >& out ) {

	float width = mesh_tile_width ( in.settings );

	out.clear ( );

	if ( !( width > 0.0f ) )
		return 0;

	int32_t x_first = stock::floor_to_int32 ( least.x / width );
	int32_t x_last = stock::floor_to_int32 ( most.x / width );
	int32_t z_first = stock::floor_to_int32 ( least.z / width );
	int32_t z_last = stock::floor_to_int32 ( most.z / width );

	for ( int32_t z = z_first; z <= z_last; z++ ) {

		for ( int32_t x = x_first; x <= x_last; x++ ) {

			int32_t range = mesh_find_range ( in, x, z );

			if ( range < 0 )
				continue;

			for ( int32_t p = 0; p < in.ranges [ range ].count; p++ )
				out.push ( in.ranges [ range ].first + p );

		}

	}

	return out.count ( );

}

bool navigation::queries_closest ( const mesh_view& in, stock::vector3 point, stock::vector3 reach, const float* costs, closest_hit& out ) {

	stock::list < int32_t > near_by;
	float best = stock::float_most;

	out = closest_hit ( );
	queries_polygons_in_tiles ( in, point - reach, point + reach, near_by );

	for ( int32_t polygon : near_by ) {

		if ( costs && !queries_passable ( in, costs, polygon ) )
			continue;

		bool inside = false;
		stock::vector3 found = queries_closest_on ( in, polygon, point, inside );
		stock::vector3 gap = found - point;

		if ( stock::abs ( gap.x ) > reach.x || stock::abs ( gap.y ) > reach.y || stock::abs ( gap.z ) > reach.z )
			continue;

		float distance = stock::length_squared ( gap );

		if ( distance < best ) {

			best = distance;
			out.polygon = polygon;
			out.point = found;
			out.distance = stock::sqrt ( distance );
			out.inside = inside;

		}

	}

	return out.polygon != QUERIES_NONE;

}

int32_t navigation::queries_locate ( const mesh_view& in, stock::vector3 point, float reach_up, float reach_down ) {

	stock::list < int32_t > near_by;
	stock::vector3 nudge = { MESH_TOUCH, 0.0f, MESH_TOUCH };
	int32_t found = QUERIES_NONE;
	float best = stock::float_most;

	queries_polygons_in_tiles ( in, point - nudge, point + nudge, near_by );

	for ( int32_t polygon : near_by ) {

		if ( !queries_inside ( in, polygon, point ) )
			continue;

		float above = point.y - queries_height ( in, polygon, point );

		if ( above > reach_up || -above > reach_down )
			continue;

		if ( stock::abs ( above ) < best ) {

			best = stock::abs ( above );
			found = polygon;

		}

	}

	return found;

}

bool navigation::queries_ray ( const mesh_view& in, int32_t start, stock::vector3 from, stock::vector3 to, const float* costs, surface_hit& out ) {

	out = surface_hit ( );

	if ( start < 0 || start >= in.polygon_count )
		return false;

	int32_t at = start;
	float now = 0.0f;
	stock::vector3 way = to - from;

	out.visited.push ( at );

	for ( int32_t guard = 0; guard <= in.polygon_count; guard++ ) {

		const mesh_polygon& one = in.polygons [ at ];
		float leave = stock::float_most;
		int32_t through = -1;
		stock::vector3 outward;

		for ( int32_t i = 0; i < one.count; i++ ) {

			stock::vector3 a = queries_corner ( in, at, i );
			stock::vector3 b = queries_corner ( in, at, ( i + 1 ) % one.count );
			stock::vector3 normal = { b.z - a.z, 0.0f, a.x - b.x };
			float toward = normal.x * way.x + normal.z * way.z;

			if ( !( toward > 0.0f ) )
				continue;

			float reach = ( normal.x * ( a.x - from.x ) + normal.z * ( a.z - from.z ) ) / toward;

			if ( reach < leave ) {

				leave = reach;
				through = i;
				outward = normal;

			}

		}

		if ( through < 0 || leave >= 1.0f ) {

			out.polygon = at;
			out.fraction = 1.0f;
			out.point = { to.x, queries_height ( in, at, to ), to.z };

			return true;

		}

		leave = stock::max ( leave, now );

		stock::vector3 crossing = from + way * leave;
		int32_t next = QUERIES_NONE;

		for ( int32_t l = 0; l < one.links_count && next == QUERIES_NONE; l++ ) {

			const mesh_link& link = in.links [ one.links_first + l ];

			if ( link.edge != through || link.to < 0 || !queries_passable ( in, costs, link.to ) )
				continue;

			if ( link.kind == MESH_LINK_TILE ) {

				float dx = link.left.x - link.right.x;
				float dz = link.left.z - link.right.z;
				float length = dx * dx + dz * dz;
				float along = length > 0.0f ? ( ( crossing.x - link.right.x ) * dx + ( crossing.z - link.right.z ) * dz ) / length : 0.0f;

				if ( along < -QUERIES_EDGE_SLACK || along > 1.0f + QUERIES_EDGE_SLACK )
					continue;

			}

			next = link.to;

		}

		if ( next == QUERIES_NONE ) {

			float size = stock::sqrt ( outward.x * outward.x + outward.z * outward.z );

			out.hit = true;
			out.fraction = leave;
			out.polygon = at;
			out.normal = size > 0.0f ? outward / size : stock::vector3 { };
			out.point = { crossing.x, queries_height ( in, at, crossing ), crossing.z };

			return true;

		}

		now = leave;
		at = next;
		out.visited.push ( at );

	}

	out.polygon = at;
	out.point = from;

	return true;

}

int32_t navigation::queries_move ( const mesh_view& in, int32_t start, stock::vector3 from, stock::vector3 to, const float* costs, stock::vector3& out ) {

	surface_hit hit;
	stock::vector3 begin = from;
	stock::vector3 aim = to;
	int32_t at = start;

	out = from;

	for ( int32_t slide = 0; slide < QUERIES_SLIDES; slide++ ) {

		if ( !queries_ray ( in, at, begin, aim, costs, hit ) )
			return at;

		at = hit.polygon;

		if ( !hit.hit ) {

			out = hit.point;

			return at;

		}

		stock::vector3 stop = hit.point - hit.normal * QUERIES_INSET;
		stock::vector3 left = aim - stop;
		float into = left.x * hit.normal.x + left.z * hit.normal.z;
		stock::vector3 along = { left.x - hit.normal.x * into, 0.0f, left.z - hit.normal.z * into };

		stop.y = queries_height ( in, at, stop );
		out = stop;
		begin = stop;
		aim = stop + along;

		if ( along.x * along.x + along.z * along.z < QUERIES_INSET * QUERIES_INSET )
			return at;

	}

	return at;

}