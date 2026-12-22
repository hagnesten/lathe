#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "workshop/shell/shell.h"
#include "workshop/views/motion/motion.h"
#include "workshop/views/curving/curving.h"

namespace tests {

	struct joints_bench {

		figures_bench made;
		workshop::shell shell;
		stock::list < uint8_t > bytes;
		fonts::face font;
		gui::node view;

	};

	bool joints_open ( check& report, joints_bench& bench, const char* clip );

	const animation::shelf_model* joints_model ( );

	workshop::motion_box joints_box ( const joints_bench& bench );

	int32_t joints_row ( joints_bench& bench, const char* joint, int32_t channel );

	float joints_middle ( const joints_bench& bench, int32_t row );

	void joints_press ( joints_bench& bench, float x, float y, bool shift, bool twice );

	void joints_drag ( joints_bench& bench, float x, float y, float to_x, float to_y );

	void joint_view_picks_and_moves_keys ( check& report );

	void joint_view_boxes_copies_and_deletes_keys ( check& report );

	void joint_view_types_values_and_makes_clips ( check& report );

	void joint_view_zooms_where_the_pointer_is ( check& report );

	bool joints_curves ( joints_bench& bench, workshop::curving_sheet& out );

	void joint_view_draws_curves_whole ( check& report );

	void joint_view_drags_curves ( check& report );

	void joints_tests ( suite& into );

}