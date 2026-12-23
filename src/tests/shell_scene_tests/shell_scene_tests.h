#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void shell_scene_view_selects_and_moves ( check& report );

	void shell_scene_view_picks_what_it_draws ( check& report );

	void shell_scene_view_grid_ends_far_out ( check& report );

	void shell_scene_view_turns_and_sizes ( check& report );

	void shell_scene_view_sizes_panels_by_their_sprite ( check& report );

	void shell_scene_view_boxes_what_is_drawn ( check& report );

	void shell_scene_tests ( suite& into );

}