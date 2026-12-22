#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::nav_mesh_3d_from > [ ] = { "scene", "children" };

	template < >
	inline constexpr const char* rows_words < lathe::nav_agent_3d_state > [ ] = { "idle", "moving", "arrived", "blocked" };

	template < >
	inline constexpr field_row rows_fields < lathe::nav_mesh_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_mesh_3d, agent_radius ),
		ROWS_FIELD ( lathe::nav_mesh_3d, agent_height ),
		ROWS_FIELD ( lathe::nav_mesh_3d, climb ),
		ROWS_FIELD ( lathe::nav_mesh_3d, slope ),
		ROWS_FIELD ( lathe::nav_mesh_3d, cell_size ),
		ROWS_FIELD ( lathe::nav_mesh_3d, tile_cells ),
		ROWS_FIELD ( lathe::nav_mesh_3d, from, .names = rows_names < lathe::nav_mesh_3d_from > ( ) ),
		ROWS_FIELD ( lathe::nav_mesh_3d, layers ),
		ROWS_FIELD ( lathe::nav_mesh_3d, built ),
		ROWS_FIELD ( lathe::nav_mesh_3d, baked )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_agent_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_agent_3d, target ),
		ROWS_FIELD ( lathe::nav_agent_3d, going ),
		ROWS_FIELD ( lathe::nav_agent_3d, face ),
		ROWS_FIELD ( lathe::nav_agent_3d, speed ),
		ROWS_FIELD ( lathe::nav_agent_3d, acceleration ),
		ROWS_FIELD ( lathe::nav_agent_3d, radius ),
		ROWS_FIELD ( lathe::nav_agent_3d, height ),
		ROWS_FIELD ( lathe::nav_agent_3d, stopping ),
		ROWS_FIELD ( lathe::nav_agent_3d, lift ),
		ROWS_FIELD ( lathe::nav_agent_3d, state, .names = rows_names < lathe::nav_agent_3d_state > ( ) ),
		ROWS_FIELD ( lathe::nav_agent_3d, corner ),
		ROWS_FIELD ( lathe::nav_agent_3d, velocity ),
		ROWS_FIELD ( lathe::nav_agent_3d, planned ),
		ROWS_FIELD ( lathe::nav_agent_3d, mesh ),
		ROWS_FIELD ( lathe::nav_agent_3d, path )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_area_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_area_3d, size ),
		ROWS_FIELD ( lathe::nav_area_3d, cost ),
		ROWS_FIELD ( lathe::nav_area_3d, blocked )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_link_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_link_3d, end ),
		ROWS_FIELD ( lathe::nav_link_3d, cost ),
		ROWS_FIELD ( lathe::nav_link_3d, both_ways )

	};

}