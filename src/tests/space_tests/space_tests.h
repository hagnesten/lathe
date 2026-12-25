#pragma once

#include "tests/suite/suite.h"
#include "workshop/views/space/space.h"

namespace tests {

	void space_boxes_are_hit_by_rays ( check& report );

	void space_view_orbits_picks_and_moves ( check& report );

	void space_makes_3d_objects ( check& report );

	void space_opens_code_in_visual_studio ( check& report );

	void space_finds_code_in_the_games_folder ( check& report );

	void space_handles_move_turn_and_size ( check& report );

	void space_keys_drag ( workshop::shell& made, float x, float y, bool down, const char* keys );

	stock::vector3d space_position ( const world::world& in, uint64_t id );

	void space_handles_follow_own_axes ( check& report );

	void space_handles_snap_by_their_steps ( check& report );

	void space_handles_latch_to_corners ( check& report );

	void space_handles_rest_on_surfaces ( check& report );

	void space_sides_keep_the_opposite_one ( check& report );

	void space_arrow_keys_nudge ( check& report );

	void space_measures_between_points ( check& report );

	void space_grid_is_moved_and_turned ( check& report );

	void space_view_flies_and_frames ( check& report );

	void space_frames_walkers_and_ropes_whole ( check& report );

	void space_inspector_names_light_kinds ( check& report );

	void space_tests ( suite& into );

}