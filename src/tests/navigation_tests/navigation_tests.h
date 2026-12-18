#pragma once

#include "tests/suite/suite.h"
#include "navigation/building/sources/sources.h"
#include "navigation/building/tiles/tiles.h"
#include "navigation/meshes/mesh/mesh.h"

#define NAVIGATION_SCENE_HASH 0xC48C2928FFFC926Aull

namespace tests {

	void navigation_box ( navigation::source_set& into, float x0, float y0, float z0, float x1, float y1, float z1, uint64_t key );

	void navigation_slab ( navigation::source_set& into, float x0, float y0, float x1, float y1, float z0, float z1, uint64_t key );

	void navigation_build ( const navigation::source_set& sources, navigation::mesh& out );

	int32_t navigation_islands ( const navigation::mesh_view& view );

	float navigation_area ( const navigation::mesh_view& view );

	bool navigation_on ( const navigation::mesh_view& view, float x, float y, float z, float& height );

	void navigation_scene ( navigation::source_set& into );

	void navigation_voxels_mark_slopes ( check& report );

	void navigation_voxels_climb_steps_and_stop_at_ledges ( check& report );

	void navigation_voxels_leave_out_low_ceilings ( check& report );

	void navigation_floor_with_a_hole_walks_around_it ( check& report );

	void navigation_ramp_joins_two_floors ( check& report );

	void navigation_heights_follow_a_ramp_to_its_ends ( check& report );

	void navigation_radius_closes_a_narrow_gap ( check& report );

	void navigation_polygons_are_convex_and_linked_both_ways ( check& report );

	void navigation_tiles_join_at_their_edges ( check& report );

	void navigation_tile_rebuild_matches_a_full_build ( check& report );

	void navigation_mesh_bytes_are_fixed ( check& report );

	void navigation_mesh_packs_and_unpacks ( check& report );

	void navigation_tests ( suite& into );

}