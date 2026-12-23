#pragma once

#include "tests/suite/suite.h"
#include "tests/shell_tests/shell_tests.h"
#include "animation/skins/skins.h"

namespace tests {

	uint64_t molding_sprite ( shell_bench& bench );

	workshop::action_result molding_act ( shell_bench& bench, const char* action, uint64_t id, const char* rest );

	double molding_farthest ( shell_bench& bench, uint64_t id );

	void molding_shapes_move_points_without_bones ( check& report );

	void molding_shapes_ride_on_bones ( check& report );

	void molding_shapes_fit_another_grid ( check& report );

	void molding_actions_are_steps ( check& report );

	void molding_weights_are_keyed ( check& report );

	void molding_bones_are_listed_without_gaps ( check& report );

	void molding_brush_drags ( check& report );

	void molding_tests ( suite& into );

}