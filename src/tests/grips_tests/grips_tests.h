#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "sdk/lathe/lathe.h"
#include "workshop/shell/shell.h"

namespace tests {

	void grips_read_write_and_refuse ( check& report );

	bool grips_bench_open ( check& report, figures_bench& made );

	lathe::rig_3d grips_rig ( const figures_bench& made );

	void grip_actions_edit_the_file_and_undo ( check& report );

	void grips_drag_controls_in_the_scene_view ( check& report );

	void grips_key_what_they_drag_when_recording ( check& report );

	void grips_show_in_the_rig_view ( check& report );

	void grips_tests ( suite& into );

}