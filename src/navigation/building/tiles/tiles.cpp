#include "navigation/building/tiles/tiles.h"
#include "navigation/building/leaps/leaps.h"
#include "navigation/building/regions/regions.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void navigation::tiles_settle ( mesh_settings& settings ) {

	auto finite = [ ] ( float value, float fallback ) {

		return stock::is_finite ( value ) ? value : fallback;

	};

	settings.cell_size = stock::clamp ( finite ( settings.cell_size, 0.2f ), 0.01f, 10.0f );
	settings.cell_height = stock::clamp ( finite ( settings.cell_height, 0.1f ), 0.01f, 10.0f );
	settings.agent_radius = stock::clamp ( finite ( settings.agent_radius, 0.4f ), 0.0f, 50.0f );
	settings.agent_height = stock::clamp ( finite ( settings.agent_height, 2.0f ), settings.cell_height, 100.0f );
	settings.climb = stock::clamp ( finite ( settings.climb, 0.4f ), 0.0f, 50.0f );
	settings.slope = stock::clamp ( finite ( settings.slope, 45.0f ), 0.0f, 89.0f );
	settings.tile_cells = stock::clamp ( settings.tile_cells, 8, 1024 );
	settings.edge_error = stock::clamp ( finite ( settings.edge_error, 1.3f ), 0.1f, 100.0f );
	settings.edge_length = stock::clamp ( finite ( settings.edge_length, 12.0f ), 0.0f, 10000.0f );
	settings.region_least = stock::clamp ( settings.region_least, 0, 1000000 );
	settings.sides_most = stock::clamp ( settings.sides_most, 3, POLYGONS_SIDES );

}

navigation::tile_cells navigation::tiles_cells ( const mesh_settings& settings ) {

	tile_cells made;

	made.radius = stock::ceil_to_int32 ( settings.agent_radius / settings.cell_size );
	made.height = stock::ceil_to_int32 ( settings.agent_height / settings.cell_height );
	made.climb = stock::floor_to_int32 ( settings.climb / settings.cell_height );
	made.border = made.radius + TILES_BORDER_EXTRA;
	made.size = settings.tile_cells;
	made.edge_length = stock::floor_to_int32 ( settings.edge_length / settings.cell_size );
	made.slope_cosine = stock::cos ( settings.slope * stock::radians_per_degree_float );

	return made;

}

physics::bounds navigation::tiles_area ( const mesh_settings& settings, int32_t x, int32_t z ) {

	tile_cells cells = tiles_cells ( settings );
	physics::bounds made;

	made.least = { static_cast < float > ( x * cells.size - cells.border ) * settings.cell_size, -FRAMES_HUGE, static_cast < float > ( z * cells.size - cells.border ) * settings.cell_size };
	made.most = { static_cast < float > ( ( x + 1 ) * cells.size + cells.border ) * settings.cell_size, FRAMES_HUGE, static_cast < float > ( ( z + 1 ) * cells.size + cells.border ) * settings.cell_size };

	return made;

}

void navigation::tiles_index ( const source_set& sources, physics::tree& out ) {

	physics::tree_clear ( out );

	for ( int32_t i = 0; i < sources.solids.count ( ); i++ )
		physics::tree_insert ( out, sources.solids [ i ].box, i );

}

void navigation::tiles_overlapping ( const source_set& sources, const physics::tree& index, const physics::bounds& area, stock::list < int32_t >& solids, stock::list < int32_t >& volumes ) {

	solids.clear ( );
	volumes.clear ( );
	physics::tree_query ( index, area, solids );

	stock::sort_stable ( solids, [ ] ( int32_t a, int32_t b ) {

		return a < b;

	} );

	for ( int32_t i = 0; i < sources.volumes.count ( ); i++ )
		if ( physics::bounds_overlap ( sources.volumes [ i ].box, area ) )
			volumes.push ( i );

}

uint64_t navigation::tiles_hash ( const mesh_settings& settings, const source_set& sources, const stock::list < int32_t >& solids, const stock::list < int32_t >& volumes, int32_t x, int32_t z ) {

	const int32_t place [ 2 ] = { x, z };
	uint64_t hash = stock::hash_bytes ( &settings, sizeof ( settings ) );

	hash = stock::hash_bytes ( place, sizeof ( place ), hash );

	for ( int32_t i : solids )
		hash = stock::hash_bytes ( &sources.solids [ i ].hash, 8, hash );

	int32_t marks = volumes.count ( );

	hash = stock::hash_bytes ( &marks, 4, hash );

	for ( int32_t i : volumes )
		hash = stock::hash_bytes ( &sources.volumes [ i ].hash, 8, hash );

	return hash;

}

bool navigation::tiles_extent ( const mesh_settings& settings, const source_set& sources, int32_t& x_first, int32_t& z_first, int32_t& x_last, int32_t& z_last ) {

	if ( sources.solids.empty ( ) )
		return false;

	tile_cells cells = tiles_cells ( settings );
	physics::bounds all;
	float width = mesh_tile_width ( settings );
	float margin = static_cast < float > ( cells.border ) * settings.cell_size;

	for ( const source& one : sources.solids )
		all = physics::bounds_join ( all, one.box );

	x_first = stock::floor_to_int32 ( ( all.least.x - margin ) / width );
	z_first = stock::floor_to_int32 ( ( all.least.z - margin ) / width );
	x_last = stock::floor_to_int32 ( ( all.most.x + margin ) / width );
	z_last = stock::floor_to_int32 ( ( all.most.z + margin ) / width );

	if ( static_cast < int64_t > ( x_last - x_first + 1 ) * ( z_last - z_first + 1 ) > TILES_MOST ) {

		int32_t middle_x = ( x_first + x_last ) / 2;
		int32_t middle_z = ( z_first + z_last ) / 2;

		x_first = middle_x - 31;
		x_last = middle_x + 32;
		z_first = middle_z - 31;
		z_last = middle_z + 32;

	}

	return true;

}

void navigation::tiles_build_one ( const mesh_settings& settings, const source_set& sources, int32_t x, int32_t z, tile_work& work, mesh_tile& out ) {

	tile_cells cells = tiles_cells ( settings );
	int32_t side = cells.size + cells.border * 2;

	heights_start ( work.heights, x * cells.size - cells.border, z * cells.size - cells.border, side, side, settings.cell_size, settings.cell_height );

	for ( int32_t index : work.solids ) {

		const source& one = sources.solids [ index ];

		work.triangles.clear ( );
		sources_triangles ( sources, one, work.triangles );

		for ( int32_t t = 0; t + 2 < work.triangles.count ( ); t += 3 ) {

			stock::vector3 a = work.triangles [ t ];
			stock::vector3 b = work.triangles [ t + 1 ];
			stock::vector3 c = work.triangles [ t + 2 ];

			heights_rasterize ( work.heights, a, b, c, heights_area_of ( a, b, c, cells.slope_cosine, one.area ), cells.climb );

		}

	}

	heights_low_obstacles ( work.heights, cells.climb );
	heights_ledges ( work.heights, cells.height, cells.climb );
	heights_low_ceilings ( work.heights, cells.height );
	openings_build ( work.heights, cells.height, cells.climb, cells.border, work.openings );
	openings_erode ( work.openings, cells.radius );

	for ( int32_t index : work.volumes )
		openings_mark ( work.openings, sources.volumes [ index ] );

	int32_t regions = regions_build ( work.openings, settings.region_least );

	outlines_build ( work.openings, regions, settings.edge_error, cells.edge_length, work.outlines );
	polygons_build ( work.openings, work.outlines, settings.sides_most, work.shapes );
	out.x = x;
	out.z = z;
	out.points = work.shapes.points;
	out.polygons = work.shapes.polygons;
	out.samples = work.shapes.samples;

	for ( polygon_point& point : out.points )
		point.next_same = POLYGONS_NONE;

}

bool navigation::tiles_same_jumps ( const stock::list < jump >& a, const stock::list < jump >& b ) {

	if ( a.count ( ) != b.count ( ) )
		return false;

	for ( int32_t i = 0; i < a.count ( ); i++ )
		if ( !( a [ i ].from == b [ i ].from ) || !( a [ i ].to == b [ i ].to ) || a [ i ].both_ways != b [ i ].both_ways || a [ i ].area != b [ i ].area || a [ i ].key != b [ i ].key || a [ i ].way != b [ i ].way )
			return false;

	return true;

}

navigation::tile_change navigation::tiles_update ( const mesh_settings& settings, const float* costs, const source_set& sources, mesh& inout, tile_work& work, const leap_set* leaps, const stock::list < tile_place >* only ) {

	tile_change change;
	mesh_settings settled = settings;
	float table [ SOURCES_AREAS ];

	tiles_settle ( settled );

	if ( costs ) {

		for ( int32_t i = 0; i < SOURCES_AREAS; i++ )
			table [ i ] = costs [ i ];

	} else {

		mesh_costs_default ( table );

	}

	if ( !stock::bytes_equal ( &settled, &inout.settings, sizeof ( settled ) ) ) {

		mesh_clear ( inout );
		change.changed = true;

	}

	if ( !stock::bytes_equal ( table, inout.costs, sizeof ( table ) ) ) {

		stock::bytes_copy ( inout.costs, table, sizeof ( table ) );
		change.changed = true;

	}

	inout.settings = settled;

	const leap_set wanted = leaps ? *leaps : leap_set ( );
	bool all = !stock::bytes_equal ( &wanted, &inout.leaps, sizeof ( wanted ) );
	stock::list < leap_place > dirty;
	stock::list < uint8_t > stayed;
	stock::list < jump > placed;
	stock::list < jump > found;
	stock::list < mesh_tile > next;

	inout.leaps = wanted;
	change.changed = change.changed || all;
	stayed.fill ( inout.tiles.count ( ), 0 );

	for ( const jump& one : inout.jumps )
		( one.kind == 0 ? placed : found ).push ( one );

	int32_t x_first = 0;
	int32_t z_first = 0;
	int32_t x_last = -1;
	int32_t z_last = -1;

	tiles_index ( sources, work.index );

	if ( !only )
		tiles_extent ( settled, sources, x_first, z_first, x_last, z_last );

	int32_t wide = x_last - x_first + 1;
	int32_t places = only ? only->count ( ) : wide * ( z_last - z_first + 1 );

	for ( int32_t i = 0; i < places; i++ ) {

		int32_t x = only ? ( *only ) [ i ].x : x_first + i % wide;
		int32_t z = only ? ( *only ) [ i ].z : z_first + i / wide;

		tiles_overlapping ( sources, work.index, tiles_area ( settled, x, z ), work.solids, work.volumes );

		if ( work.solids.empty ( ) && !only )
			continue;

		uint64_t hash = tiles_hash ( settled, sources, work.solids, work.volumes, x, z );
		int32_t old = mesh_find_tile ( inout, x, z );

		if ( old != MESH_NONE && inout.tiles [ old ].hash == hash ) {

			stayed [ old ] = 1;
			next.push ( stock::move ( inout.tiles [ old ] ) );
			change.kept++;

			continue;

		}

		mesh_tile made;

		tiles_build_one ( settled, sources, x, z, work, made );
		made.hash = hash;
		dirty.push ( { x, z } );
		next.push ( stock::move ( made ) );
		change.rebuilt++;

	}

	for ( int32_t i = 0; i < stayed.count ( ); i++ )
		if ( !stayed [ i ] )
			dirty.push ( { inout.tiles [ i ].x, inout.tiles [ i ].z } );

	change.dropped = inout.tiles.count ( ) - change.kept;

	if ( change.rebuilt > 0 || change.dropped > 0 )
		change.changed = true;

	inout.tiles = stock::move ( next );

	if ( !tiles_same_jumps ( placed, sources.jumps ) ) {

		change.changed = true;
		all = true;

	}

	if ( !change.changed )
		return change;

	inout.jumps = sources.jumps;
	mesh_assemble ( inout );

	if ( leaps_find ( inout, sources, work.index, dirty, all, found ) )
		mesh_assemble ( inout );

	return change;

}

navigation::tile_change navigation::tiles_build_all ( const mesh_settings& settings, const float* costs, const source_set& sources, mesh& out, const leap_set* leaps ) {

	tile_work work;

	mesh_clear ( out );
	out.settings = mesh_settings ( );
	out.settings.cell_size = 0.0f;

	return tiles_update ( settings, costs, sources, out, work, leaps );

}