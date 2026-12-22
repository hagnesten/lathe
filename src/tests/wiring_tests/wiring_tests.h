#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "workshop/shell/shell.h"
#include "animation/skeletal/wiring/wiring.h"
#include "animation/skeletal/skeletons/skeletons.h"

namespace tests {

	extern const char* const wiring_test_file;

	bool wiring_open ( check& report, const char* letters, animation::wiring& made );

	void wiring_refused ( check& report, const char* letters, const char* wanted );

	void rig_graphs_read_write_and_refuse ( check& report );

	void rig_graphs_work_out_values_in_order ( check& report );

	void rig_graphs_pose_joints_from_their_controls ( check& report );

	void rig_graphs_put_what_is_read_first ( check& report );

	void rigs_pose_characters_on_the_tick_and_rewind ( check& report );

	stock::text wiring_file ( const figures_bench& made );

	const animation::wiring* wiring_kept ( );

	void rig_actions_edit_the_file_and_undo ( check& report );

	void rig_controls_pose_a_stopped_character ( check& report );

	void rig_controls_are_keyed_and_files_read_again ( check& report );

	void wiring_drag ( workshop::shell& shell, const float* from, const float* to );

	void rig_view_connects_and_moves_nodes ( check& report );

	void wiring_tests ( suite& into );

}