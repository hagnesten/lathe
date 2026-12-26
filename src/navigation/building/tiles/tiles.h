#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "physics/collision/tree/tree.h"
#include "navigation/building/sources/sources.h"
#include "navigation/building/heights/heights.h"
#include "navigation/building/openings/openings.h"
#include "navigation/building/outlines/outlines.h"
#include "navigation/building/polygons/polygons.h"
#include "navigation/meshes/mesh/mesh.h"

#define TILES_BORDER_EXTRA 3
#define TILES_MOST 4096

namespace navigation {

	struct tile_cells {

		int32_t radius = 0;
		int32_t height = 0;
		int32_t climb = 0;
		int32_t border = 0;
		int32_t size = 0;
		int32_t edge_length = 0;
		float slope_cosine = 0.0f;

	};

	struct tile_work {

		height_field heights;
		open_field openings;
		stock::list < outline > outlines;
		polygon_set shapes;
		stock::list < stock::vector3 > triangles;
		stock::list < int32_t > solids;
		stock::list < int32_t > volumes;
		physics::tree index;

	};

	struct tile_place {

		int32_t x = 0;
		int32_t z = 0;

	};

	struct tile_change {

		int32_t rebuilt = 0;
		int32_t kept = 0;
		int32_t dropped = 0;
		bool changed = false;

	};

	void tiles_settle ( mesh_settings& settings );

	tile_cells tiles_cells ( const mesh_settings& settings );

	physics::bounds tiles_area ( const mesh_settings& settings, int32_t x, int32_t z );

	void tiles_index ( const source_set& sources, physics::tree& out );

	void tiles_overlapping ( const source_set& sources, const physics::tree& index, const physics::bounds& area, stock::list < int32_t >& solids, stock::list < int32_t >& volumes );

	uint64_t tiles_hash ( const mesh_settings& settings, const source_set& sources, const stock::list < int32_t >& solids, const stock::list < int32_t >& volumes, int32_t x, int32_t z );

	bool tiles_extent ( const mesh_settings& settings, const source_set& sources, int32_t& x_first, int32_t& z_first, int32_t& x_last, int32_t& z_last );

	void tiles_build_one ( const mesh_settings& settings, const source_set& sources, int32_t x, int32_t z, tile_work& work, mesh_tile& out );

	tile_change tiles_update ( const mesh_settings& settings, const float* costs, const source_set& sources, mesh& inout, tile_work& work, const leap_set* leaps = nullptr, const stock::list < tile_place >* only = nullptr );

	tile_change tiles_build_all ( const mesh_settings& settings, const float* costs, const source_set& sources, mesh& out, const leap_set* leaps = nullptr );

	bool tiles_same_jumps ( const stock::list < jump >& a, const stock::list < jump >& b );

}