#include "navigation/meshes/mesh/mesh.h"
#include "navigation/meshes/queries/queries.h"
#include "navigation/meshes/rooms/rooms.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void navigation::mesh_costs_default ( float* costs ) {

	for ( int32_t i = 0; i < SOURCES_AREAS; i++ )
		costs [ i ] = 1.0f;

	costs [ SOURCES_AREA_NONE ] = MESH_BLOCKED;

}

void navigation::mesh_clear ( mesh& of ) {

	of.tiles.clear ( );
	of.jumps.clear ( );
	of.points.clear ( );
	of.corners.clear ( );
	of.polygons.clear ( );
	of.links.clear ( );
	of.ranges.clear ( );
	of.details.clear ( );
	of.rooms.clear ( );
	of.doors.clear ( );

}

float navigation::mesh_tile_width ( const mesh_settings& settings ) {

	return static_cast < float > ( settings.tile_cells ) * settings.cell_size;

}

stock::vector3 navigation::mesh_point ( const mesh_settings& settings, const polygon_point& point ) {

	return { static_cast < float > ( point.x ) * settings.cell_size, point.top, static_cast < float > ( point.z ) * settings.cell_size };

}

int32_t navigation::mesh_find_tile ( const mesh& in, int32_t x, int32_t z ) {

	int32_t low = 0;
	int32_t high = in.tiles.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const mesh_tile& one = in.tiles [ middle ];

		if ( one.z == z && one.x == x )
			return middle;

		if ( one.z < z || ( one.z == z && one.x < x ) )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return MESH_NONE;

}

int32_t navigation::mesh_find_range ( const mesh_view& in, int32_t x, int32_t z ) {

	int32_t low = 0;
	int32_t high = in.range_count - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const mesh_range& one = in.ranges [ middle ];

		if ( one.z == z && one.x == x )
			return middle;

		if ( one.z < z || ( one.z == z && one.x < x ) )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return MESH_NONE;

}

void navigation::mesh_middle ( mesh& of, int32_t polygon ) {

	mesh_polygon& one = of.polygons [ polygon ];
	stock::vector3 sum;

	for ( int32_t i = 0; i < one.count; i++ )
		sum = sum + of.points [ of.corners [ one.first + i ] ];

	one.middle = one.count > 0 ? sum / static_cast < float > ( one.count ) : sum;

}

void navigation::mesh_tile_edges ( mesh& of, int32_t polygon, int32_t edge, int32_t side ) {

	const int32_t steps_x [ 4 ] = { -1, 0, 1, 0 };
	const int32_t steps_z [ 4 ] = { 0, 1, 0, -1 };
	const mesh_polygon& own = of.polygons [ polygon ];
	const mesh_tile& here = of.tiles [ own.tile ];
	int32_t there = mesh_find_tile ( of, here.x + steps_x [ side ], here.z + steps_z [ side ] );

	if ( there == MESH_NONE )
		return;

	int32_t facing = POLYGONS_EDGE_SIDE - ( ( side + 2 ) & 3 );
	bool along_z = side == 0 || side == 2;
	stock::vector3 a = of.points [ of.corners [ own.first + edge ] ];
	stock::vector3 b = of.points [ of.corners [ own.first + ( edge + 1 ) % own.count ] ];
	float a_at = along_z ? a.z : a.x;
	float b_at = along_z ? b.z : b.x;
	float tiny = of.settings.cell_size * 0.01f;

	auto at_along = [ along_z ] ( stock::vector3 from, stock::vector3 to, float where ) {

		float start = along_z ? from.z : from.x;
		float finish = along_z ? to.z : to.x;
		float amount = finish != start ? ( where - start ) / ( finish - start ) : 0.0f;

		return from + ( to - from ) * amount;

	};

	const mesh_tile& other = of.tiles [ there ];

	if ( there >= of.ranges.count ( ) )
		return;

	for ( int32_t q = 0; q < other.polygons.count ( ); q++ ) {

		const tile_polygon& theirs = other.polygons [ q ];
		int32_t global = of.ranges [ there ].first + q;
		const mesh_polygon& placed = of.polygons [ global ];

		for ( int32_t e = 0; e < theirs.count; e++ ) {

			if ( theirs.neighbors [ e ] != facing )
				continue;

			stock::vector3 c = of.points [ of.corners [ placed.first + e ] ];
			stock::vector3 d = of.points [ of.corners [ placed.first + ( e + 1 ) % placed.count ] ];
			float c_at = along_z ? c.z : c.x;
			float d_at = along_z ? d.z : d.x;
			float low = stock::max ( stock::min ( a_at, b_at ), stock::min ( c_at, d_at ) );
			float high = stock::min ( stock::max ( a_at, b_at ), stock::max ( c_at, d_at ) );

			if ( high - low < tiny )
				continue;

			stock::vector3 ours_low = at_along ( a, b, low );
			stock::vector3 ours_high = at_along ( a, b, high );
			stock::vector3 theirs_low = at_along ( c, d, low );
			stock::vector3 theirs_high = at_along ( c, d, high );

			if ( stock::abs ( ours_low.y - theirs_low.y ) > of.settings.climb || stock::abs ( ours_high.y - theirs_high.y ) > of.settings.climb )
				continue;

			mesh_link made;

			made.to = global;
			made.edge = edge;
			made.kind = MESH_LINK_TILE;
			made.left = b_at > a_at ? ours_high : ours_low;
			made.right = b_at > a_at ? ours_low : ours_high;
			of.links.push ( made );

		}

	}

}

void navigation::mesh_connect_jumps ( mesh& of ) {

	int32_t ground = of.polygons.count ( );
	stock::list < int32_t > starts;
	stock::list < int32_t > ends;
	stock::list < stock::vector3 > froms;
	stock::list < stock::vector3 > tos;
	mesh_view view = mesh_view_of ( of );
	float across = of.settings.agent_radius * 2.0f + of.settings.cell_size * 2.0f;
	stock::vector3 reach = { across, of.settings.climb + of.settings.agent_height * 0.5f, across };

	for ( const jump& one : of.jumps ) {

		closest_hit start;
		closest_hit end;

		queries_closest ( view, one.from, reach, nullptr, start );
		queries_closest ( view, one.to, reach, nullptr, end );
		starts.push ( start.polygon );
		ends.push ( end.polygon );
		froms.push ( start.polygon != QUERIES_NONE ? start.point : one.from );
		tos.push ( end.polygon != QUERIES_NONE ? end.point : one.to );

	}

	for ( int32_t j = 0; j < of.jumps.count ( ); j++ ) {

		mesh_polygon made;

		made.first = of.corners.count ( );
		made.count = 2;
		made.area = of.jumps [ j ].area;
		made.kind = MESH_POLYGON_JUMP;
		made.leap = of.jumps [ j ].kind;
		made.way = of.jumps [ j ].way;
		made.middle = ( froms [ j ] + tos [ j ] ) * 0.5f;
		of.points.push ( froms [ j ] );
		of.corners.push ( of.points.count ( ) - 1 );
		of.points.push ( tos [ j ] );
		of.corners.push ( of.points.count ( ) - 1 );
		of.polygons.push ( made );

	}

	stock::list < mesh_link > moved;
	stock::list < int32_t > firsts;
	stock::list < int32_t > counts;
	stock::list < int32_t > heads;
	stock::list < int32_t > nexts;

	heads.fill ( ground, MESH_NONE );
	nexts.fill ( of.jumps.count ( ) * 2, MESH_NONE );

	auto wait_at = [ & ] ( int32_t polygon, int32_t entry ) {

		nexts [ entry ] = heads [ polygon ];
		heads [ polygon ] = entry;

	};

	for ( int32_t j = of.jumps.count ( ) - 1; j >= 0; j-- ) {

		if ( starts [ j ] == QUERIES_NONE || ends [ j ] == QUERIES_NONE )
			continue;

		if ( of.jumps [ j ].both_ways )
			wait_at ( ends [ j ], j * 2 + 1 );

		wait_at ( starts [ j ], j * 2 );

	}

	for ( int32_t p = 0; p < ground; p++ ) {

		const mesh_polygon& one = of.polygons [ p ];

		firsts.push ( moved.count ( ) );

		for ( int32_t l = 0; l < one.links_count; l++ )
			moved.push ( of.links [ one.links_first + l ] );

		for ( int32_t entry = heads [ p ]; entry != MESH_NONE; entry = nexts [ entry ] ) {

			int32_t j = entry / 2;
			mesh_link made;

			made.to = ground + j;
			made.kind = MESH_LINK_JUMP;
			made.left = entry % 2 == 0 ? froms [ j ] : tos [ j ];
			made.right = made.left;
			moved.push ( made );

		}

		counts.push ( moved.count ( ) - firsts.back ( ) );

	}

	for ( int32_t j = 0; j < of.jumps.count ( ); j++ ) {

		firsts.push ( moved.count ( ) );

		if ( starts [ j ] != QUERIES_NONE && ends [ j ] != QUERIES_NONE ) {

			mesh_link out;

			out.to = ends [ j ];
			out.kind = MESH_LINK_JUMP;
			out.left = tos [ j ];
			out.right = tos [ j ];
			moved.push ( out );

			if ( of.jumps [ j ].both_ways ) {

				mesh_link back;

				back.to = starts [ j ];
				back.kind = MESH_LINK_JUMP;
				back.left = froms [ j ];
				back.right = froms [ j ];
				moved.push ( back );

			}

		}

		counts.push ( moved.count ( ) - firsts.back ( ) );

	}

	of.links = stock::move ( moved );

	for ( int32_t p = 0; p < of.polygons.count ( ); p++ ) {

		of.polygons [ p ].links_first = firsts [ p ];
		of.polygons [ p ].links_count = counts [ p ];

	}

}

void navigation::mesh_assemble ( mesh& of ) {

	of.points.clear ( );
	of.corners.clear ( );
	of.polygons.clear ( );
	of.links.clear ( );
	of.ranges.clear ( );
	of.details.clear ( );
	of.rooms.clear ( );
	of.doors.clear ( );

	for ( int32_t t = 0; t < of.tiles.count ( ); t++ ) {

		const mesh_tile& tile = of.tiles [ t ];
		mesh_range range;
		int32_t base = of.points.count ( );
		int32_t samples = of.details.count ( );

		range.x = tile.x;
		range.z = tile.z;
		range.first = of.polygons.count ( );

		for ( const polygon_point& point : tile.points )
			of.points.push ( mesh_point ( of.settings, point ) );

		of.details.add ( tile.samples.data ( ), tile.samples.count ( ) );

		for ( const tile_polygon& shape : tile.polygons ) {

			mesh_polygon made;

			made.first = of.corners.count ( );
			made.count = shape.count;
			made.tile = t;
			made.area = shape.area;
			made.plane [ 0 ] = shape.plane [ 0 ];
			made.plane [ 1 ] = shape.plane [ 1 ];
			made.plane [ 2 ] = shape.plane [ 2 ];
			made.detail_first = samples + shape.detail_first;
			made.detail_count = shape.detail_count;

			for ( int32_t k = 0; k < shape.count; k++ )
				of.corners.push ( base + shape.corners [ k ] );

			of.polygons.push ( made );
			mesh_middle ( of, of.polygons.count ( ) - 1 );

		}

		range.count = of.polygons.count ( ) - range.first;
		of.ranges.push ( range );

	}

	for ( int32_t p = 0; p < of.polygons.count ( ); p++ ) {

		mesh_polygon& one = of.polygons [ p ];
		const mesh_range& range = of.ranges [ one.tile ];
		const tile_polygon& shape = of.tiles [ one.tile ].polygons [ p - range.first ];

		one.links_first = of.links.count ( );

		for ( int32_t e = 0; e < shape.count; e++ ) {

			int32_t neighbor = shape.neighbors [ e ];

			if ( neighbor >= 0 ) {

				mesh_link made;

				made.to = range.first + neighbor;
				made.edge = e;
				made.kind = MESH_LINK_EDGE;
				made.left = of.points [ of.corners [ one.first + ( e + 1 ) % one.count ] ];
				made.right = of.points [ of.corners [ one.first + e ] ];
				of.links.push ( made );

			} else if ( neighbor <= POLYGONS_EDGE_SIDE ) {

				mesh_tile_edges ( of, p, e, POLYGONS_EDGE_SIDE - neighbor );

			}

		}

		of.polygons [ p ].links_count = of.links.count ( ) - of.polygons [ p ].links_first;

	}

	mesh_connect_jumps ( of );
	rooms_build ( of );

}

navigation::mesh_view navigation::mesh_view_of ( const mesh& of ) {

	mesh_view view;

	view.settings = of.settings;
	view.costs = of.costs;
	view.kinds = of.kinds;
	view.points = of.points.data ( );
	view.corners = of.corners.data ( );
	view.polygons = of.polygons.data ( );
	view.links = of.links.data ( );
	view.ranges = of.ranges.data ( );
	view.details = of.details.data ( );
	view.rooms = of.rooms.data ( );
	view.doors = of.doors.data ( );
	view.point_count = of.points.count ( );
	view.corner_count = of.corners.count ( );
	view.polygon_count = of.polygons.count ( );
	view.link_count = of.links.count ( );
	view.range_count = of.ranges.count ( );
	view.detail_count = of.details.count ( );
	view.room_count = of.rooms.count ( );
	view.door_count = of.doors.count ( );

	return view;

}

void navigation::mesh_put ( stock::list < uint8_t >& out, const void* bytes, int64_t size ) {

	if ( size > 0 )
		out.add ( static_cast < const uint8_t* > ( bytes ), static_cast < int32_t > ( size ) );

}

int32_t navigation::mesh_align ( stock::list < uint8_t >& out ) {

	while ( out.count ( ) % 8 != 0 )
		out.push ( 0 );

	return out.count ( );

}

void navigation::mesh_pack ( const mesh& of, stock::list < uint8_t >& out ) {

	mesh_head head;

	head.settings = of.settings;

	for ( int32_t i = 0; i < SOURCES_AREAS; i++ )
		head.costs [ i ] = of.costs [ i ];

	head.leaps = of.leaps;
	stock::bytes_copy ( head.kinds, of.kinds, SOURCES_AREAS );

	head.tiles = of.tiles.count ( );
	head.jumps = of.jumps.count ( );
	head.points = of.points.count ( );
	head.corners = of.corners.count ( );
	head.polygons = of.polygons.count ( );
	head.links = of.links.count ( );
	head.ranges = of.ranges.count ( );
	head.details = of.details.count ( );
	head.rooms = of.rooms.count ( );
	head.doors = of.doors.count ( );
	out.clear ( );
	mesh_put ( out, &head, sizeof ( head ) );

	int32_t tiles_from = mesh_align ( out );

	for ( const mesh_tile& tile : of.tiles ) {

		mesh_tile_head made;

		made.x = tile.x;
		made.z = tile.z;
		made.hash = tile.hash;
		made.points = tile.points.count ( );
		made.polygons = tile.polygons.count ( );
		made.samples = tile.samples.count ( );
		mesh_put ( out, &made, sizeof ( made ) );
		mesh_put ( out, tile.points.data ( ), static_cast < int64_t > ( tile.points.count ( ) ) * sizeof ( polygon_point ) );
		mesh_put ( out, tile.polygons.data ( ), static_cast < int64_t > ( tile.polygons.count ( ) ) * sizeof ( tile_polygon ) );
		mesh_put ( out, tile.samples.data ( ), static_cast < int64_t > ( tile.samples.count ( ) ) * sizeof ( polygon_sample ) );
		mesh_align ( out );

	}

	int32_t tile_bytes = out.count ( ) - tiles_from;

	stock::bytes_copy ( out.data ( ) + __builtin_offsetof ( mesh_head, tile_bytes ), &tile_bytes, 4 );

	for ( const jump& one : of.jumps ) {

		mesh_jump_record made;

		made.from = one.from;
		made.to = one.to;
		made.key = one.key;
		made.both_ways = one.both_ways ? 1 : 0;
		made.area = one.area;
		made.kind = one.kind;
		made.way = one.way;
		mesh_put ( out, &made, sizeof ( made ) );

	}

	mesh_align ( out );
	mesh_put ( out, of.points.data ( ), static_cast < int64_t > ( of.points.count ( ) ) * sizeof ( stock::vector3 ) );
	mesh_align ( out );
	mesh_put ( out, of.corners.data ( ), static_cast < int64_t > ( of.corners.count ( ) ) * 4 );
	mesh_align ( out );
	mesh_put ( out, of.polygons.data ( ), static_cast < int64_t > ( of.polygons.count ( ) ) * sizeof ( mesh_polygon ) );
	mesh_align ( out );
	mesh_put ( out, of.links.data ( ), static_cast < int64_t > ( of.links.count ( ) ) * sizeof ( mesh_link ) );
	mesh_align ( out );
	mesh_put ( out, of.ranges.data ( ), static_cast < int64_t > ( of.ranges.count ( ) ) * sizeof ( mesh_range ) );
	mesh_align ( out );
	mesh_put ( out, of.details.data ( ), static_cast < int64_t > ( of.details.count ( ) ) * sizeof ( polygon_sample ) );
	mesh_align ( out );
	mesh_put ( out, of.rooms.data ( ), static_cast < int64_t > ( of.rooms.count ( ) ) * sizeof ( mesh_room ) );
	mesh_align ( out );
	mesh_put ( out, of.doors.data ( ), static_cast < int64_t > ( of.doors.count ( ) ) * sizeof ( mesh_door ) );
	mesh_align ( out );

}

bool navigation::mesh_view_bytes ( const uint8_t* bytes, int32_t size, mesh_view& out ) {

	out = mesh_view ( );

	if ( !bytes || size < static_cast < int32_t > ( sizeof ( mesh_head ) ) )
		return false;

	mesh_head head;

	stock::bytes_copy ( &head, bytes, sizeof ( head ) );

	if ( head.magic != MESH_MAGIC || head.format != MESH_FORMAT || head.tile_bytes < 0 || head.points < 0 || head.corners < 0 || head.polygons < 0 || head.links < 0 || head.ranges < 0 || head.jumps < 0 || head.details < 0 || head.rooms < 0 || head.doors < 0 )
		return false;

	auto rounded = [ ] ( int64_t at ) {

		return ( at + 7 ) & ~static_cast < int64_t > ( 7 );

	};

	int64_t at = rounded ( sizeof ( mesh_head ) ) + head.tile_bytes;

	at = rounded ( at + static_cast < int64_t > ( head.jumps ) * sizeof ( mesh_jump_record ) );

	int64_t points_at = at;

	at = rounded ( at + static_cast < int64_t > ( head.points ) * sizeof ( stock::vector3 ) );

	int64_t corners_at = at;

	at = rounded ( at + static_cast < int64_t > ( head.corners ) * 4 );

	int64_t polygons_at = at;

	at = rounded ( at + static_cast < int64_t > ( head.polygons ) * sizeof ( mesh_polygon ) );

	int64_t links_at = at;

	at = rounded ( at + static_cast < int64_t > ( head.links ) * sizeof ( mesh_link ) );

	int64_t ranges_at = at;

	at = rounded ( at + static_cast < int64_t > ( head.ranges ) * sizeof ( mesh_range ) );

	int64_t details_at = at;

	at = rounded ( at + static_cast < int64_t > ( head.details ) * sizeof ( polygon_sample ) );

	int64_t rooms_at = at;

	at = rounded ( at + static_cast < int64_t > ( head.rooms ) * sizeof ( mesh_room ) );

	int64_t doors_at = at;

	at = rounded ( at + static_cast < int64_t > ( head.doors ) * sizeof ( mesh_door ) );

	if ( at > size )
		return false;

	out.settings = head.settings;
	out.costs = reinterpret_cast < const float* > ( bytes + __builtin_offsetof ( mesh_head, costs ) );
	out.kinds = bytes + __builtin_offsetof ( mesh_head, kinds );
	out.points = reinterpret_cast < const stock::vector3* > ( bytes + points_at );
	out.corners = reinterpret_cast < const int32_t* > ( bytes + corners_at );
	out.polygons = reinterpret_cast < const mesh_polygon* > ( bytes + polygons_at );
	out.links = reinterpret_cast < const mesh_link* > ( bytes + links_at );
	out.ranges = reinterpret_cast < const mesh_range* > ( bytes + ranges_at );
	out.details = reinterpret_cast < const polygon_sample* > ( bytes + details_at );
	out.rooms = reinterpret_cast < const mesh_room* > ( bytes + rooms_at );
	out.doors = reinterpret_cast < const mesh_door* > ( bytes + doors_at );
	out.point_count = head.points;
	out.corner_count = head.corners;
	out.polygon_count = head.polygons;
	out.link_count = head.links;
	out.range_count = head.ranges;
	out.detail_count = head.details;
	out.room_count = head.rooms;
	out.door_count = head.doors;

	return true;

}

bool navigation::mesh_unpack ( const uint8_t* bytes, int32_t size, mesh& out ) {

	mesh_view view;

	mesh_clear ( out );

	if ( !mesh_view_bytes ( bytes, size, view ) )
		return false;

	mesh_head head;

	stock::bytes_copy ( &head, bytes, sizeof ( head ) );
	out.settings = head.settings;

	for ( int32_t i = 0; i < SOURCES_AREAS; i++ )
		out.costs [ i ] = head.costs [ i ];

	out.leaps = head.leaps;
	stock::bytes_copy ( out.kinds, head.kinds, SOURCES_AREAS );

	int64_t at = ( sizeof ( mesh_head ) + 7 ) & ~static_cast < int64_t > ( 7 );
	int64_t tiles_end = at + head.tile_bytes;

	for ( int32_t t = 0; t < head.tiles; t++ ) {

		mesh_tile_head made;

		if ( at + static_cast < int64_t > ( sizeof ( made ) ) > tiles_end )
			return false;

		stock::bytes_copy ( &made, bytes + at, sizeof ( made ) );
		at += sizeof ( made );

		int64_t points_size = static_cast < int64_t > ( made.points ) * sizeof ( polygon_point );
		int64_t polygons_size = static_cast < int64_t > ( made.polygons ) * sizeof ( tile_polygon );
		int64_t samples_size = static_cast < int64_t > ( made.samples ) * sizeof ( polygon_sample );

		if ( made.points < 0 || made.polygons < 0 || made.samples < 0 || at + points_size + polygons_size + samples_size > tiles_end )
			return false;

		mesh_tile tile;

		tile.x = made.x;
		tile.z = made.z;
		tile.hash = made.hash;
		tile.points.resize ( made.points );
		tile.polygons.resize ( made.polygons );
		tile.samples.resize ( made.samples );
		stock::bytes_copy ( tile.points.data ( ), bytes + at, points_size );
		at += points_size;
		stock::bytes_copy ( tile.polygons.data ( ), bytes + at, polygons_size );
		at += polygons_size;
		stock::bytes_copy ( tile.samples.data ( ), bytes + at, samples_size );
		at = ( at + samples_size + 7 ) & ~static_cast < int64_t > ( 7 );
		out.tiles.push ( stock::move ( tile ) );

	}

	at = tiles_end;

	for ( int32_t j = 0; j < head.jumps; j++ ) {

		mesh_jump_record made;
		jump one;

		stock::bytes_copy ( &made, bytes + at, sizeof ( made ) );
		at += sizeof ( made );
		one.from = made.from;
		one.to = made.to;
		one.key = made.key;
		one.both_ways = made.both_ways != 0;
		one.area = made.area;
		one.kind = made.kind;
		one.way = made.way;
		out.jumps.push ( one );

	}

	out.points.add ( view.points, view.point_count );
	out.corners.add ( view.corners, view.corner_count );
	out.polygons.add ( view.polygons, view.polygon_count );
	out.links.add ( view.links, view.link_count );
	out.ranges.add ( view.ranges, view.range_count );
	out.details.add ( view.details, view.detail_count );
	out.rooms.add ( view.rooms, view.room_count );
	out.doors.add ( view.doors, view.door_count );

	return true;

}

uint64_t navigation::mesh_hash ( const mesh& of ) {

	stock::list < uint8_t > bytes;

	mesh_pack ( of, bytes );

	return stock::hash_bytes ( bytes.data ( ), bytes.count ( ) );

}