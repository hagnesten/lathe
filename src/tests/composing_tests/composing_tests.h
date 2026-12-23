#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/machining_tests/machining_tests.h"
#include "animation/skeletal/composing/composing.h"

namespace tests {

	extern const char* const composing_machine;

	bool composing_shown ( const animation::shelf_model& model, animation::machine& made, const char* pose, const animation::animator_input& input, animation::pose& out );

	bool composing_same ( const animation::pose& a, const animation::pose& b );

	float composing_turned ( const animation::pose& a, const animation::pose& b );

	bool composing_refused ( const char* poses, const char* says );

	void pose_graphs_wired_from_layers_pose_the_same ( check& report );

	void pose_graphs_blend_add_pick_and_mirror ( check& report );

	void pose_graphs_work_out_only_what_shows ( check& report );

	void pose_graphs_read_write_and_refuse ( check& report );

	void pose_graph_actions_edit_the_file_and_undo ( check& report );

	void pose_graph_view_connects_and_moves_poses ( check& report );

	void composing_tests ( suite& into );

}