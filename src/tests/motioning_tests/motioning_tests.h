#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"

namespace tests {

	bool motioning_open ( check& report, figures_bench& made, workshop::animation_state& view );

	int32_t motioning_keys ( const char* clip, const char* joint, int32_t channel );

	bool motioning_file_there ( const figures_bench& made );

	void joint_keys_are_set_moved_and_undone ( check& report );

	void joint_keys_copy_and_take_curves ( check& report );

	void joint_clips_are_made_and_dropped ( check& report );

	void motion_files_edited_outside_are_read_again ( check& report );

	void motioning_tests ( suite& into );

}