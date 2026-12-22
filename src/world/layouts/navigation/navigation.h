#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::nav_mesh_3d_from > [ ] = { "scene", "children" };

	template < >
	inline constexpr const char* rows_words < lathe::nav_agent_3d_state > [ ] = { "idle", "moving", "arrived", "blocked" };

	template < >
	inline constexpr field_row rows_fields < lathe::nav_mesh_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_mesh_3d, agent_radius, .least = 0.0, .most = 50.0, .tip = "Meters kept clear of walls and drops" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, agent_height, .least = 0.0, .most = 100.0, .tip = "Meters of room an agent needs above the ground" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, climb, .least = 0.0, .most = 50.0, .tip = "The highest step an agent walks up or down, in meters" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, slope, .least = 0.0, .most = 89.0, .tip = "The steepest ground that is walkable, in degrees" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, cell_size, .least = 0.01, .most = 10.0, .tip = "The size of the voxels, in meters; smaller follows shapes more closely and builds slower" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, tile_cells, .least = 8.0, .most = 1024.0, .tip = "Cells across each square tile of the mesh" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, from, .names = rows_names < lathe::nav_mesh_3d_from > ( ), .tip = "The whole scene, or only the entities under this one" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, layers, .tip = "A mask of the collider layers that count" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, built ),
		ROWS_FIELD ( lathe::nav_mesh_3d, baked )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_agent_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_agent_3d, target, .tip = "Where to go, in world space" ),
		ROWS_FIELD ( lathe::nav_agent_3d, going, .tip = "On walks to the target, off slows to a stop" ),
		ROWS_FIELD ( lathe::nav_agent_3d, face, .tip = "Turns the entity the way it walks" ),
		ROWS_FIELD ( lathe::nav_agent_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::nav_agent_3d, speed, .tip = "Meters a second at most" ),
		ROWS_FIELD ( lathe::nav_agent_3d, acceleration, .tip = "Meters a second per second; 0 walks at full speed at once" ),
		ROWS_FIELD ( lathe::nav_agent_3d, radius, .tip = "The agent's radius, for keeping agents apart" ),
		ROWS_FIELD ( lathe::nav_agent_3d, height, .tip = "The agent's height, for keeping agents apart" ),
		ROWS_FIELD ( lathe::nav_agent_3d, stopping, .tip = "How far short of the target it stops, in meters" ),
		ROWS_FIELD ( lathe::nav_agent_3d, lift, .tip = "How far above its feet the entity's position is, in meters" ),
		ROWS_FIELD ( lathe::nav_agent_3d, state, .names = rows_names < lathe::nav_agent_3d_state > ( ) ),
		ROWS_FIELD ( lathe::nav_agent_3d, corner ),
		ROWS_FIELD ( lathe::nav_agent_3d, velocity ),
		ROWS_FIELD ( lathe::nav_agent_3d, planned ),
		ROWS_FIELD ( lathe::nav_agent_3d, mesh, .tip = "The navigation mesh to walk; none walks the first one" ),
		ROWS_FIELD ( lathe::nav_agent_3d, path )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_area_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_area_3d, size ),
		ROWS_FIELD ( lathe::nav_area_3d, cost ),
		ROWS_FIELD ( lathe::nav_area_3d, blocked ),
		ROWS_FIELD ( lathe::nav_area_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_link_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_link_3d, end ),
		ROWS_FIELD ( lathe::nav_link_3d, cost ),
		ROWS_FIELD ( lathe::nav_link_3d, both_ways ),
		ROWS_FIELD ( lathe::nav_link_3d, spare, .spare = true )

	};

}