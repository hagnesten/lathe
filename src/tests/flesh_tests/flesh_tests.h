#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "workshop/shell/shell.h"
#include "models/model/model.h"
#include "models/flesh/flesh.h"
#include "animation/flesh/growing/growing.h"
#include "animation/flesh/settling/settling.h"
#include "stock/math/vectors/vectors.h"

#define FLESH_RINGS 33
#define FLESH_SIDES 16
#define FLESH_HALF 1.0f
#define FLESH_THICK 0.2f
#define FLESH_SOFT 0.25f

namespace tests {

	void flesh_limb ( models::model& out );

	float flesh_stretched ( const animation::settling_region& of, const stock::list < stock::vector3 >& at );

	float flesh_through ( const animation::settling_region& of, stock::vector3 across, const stock::list < stock::vector3 >& at );

	void flesh_drawn ( const models::model& from, const models::flesh& with, stock::quaternion turn, bool corrected, stock::list < stock::vector3 >& out );

	void flesh_settles_to_its_length_and_volume ( check& report );

	void flesh_stays_out_of_itself_at_a_crease ( check& report );

	void flesh_shapes_are_the_ones_that_matter ( check& report );

	void flesh_net_learns_what_it_is_shown ( check& report );

	void flesh_drawn_from_the_net_is_close_to_settled ( check& report );

	void flesh_is_the_same_on_any_number_of_threads ( check& report );

	void flesh_files_read_write_and_refuse ( check& report );

	bool flesh_bench_open ( check& report, figures_bench& made );

	const animation::shelf_model* flesh_arm ( );

	void flesh_actions_make_remove_and_undo ( check& report );

	void flesh_is_drawn_with_the_model ( check& report );

	void flesh_press_after ( workshop::shell& shell, const char* before, const char* words );

	void flesh_view_makes_and_removes ( check& report );

	void flesh_tests ( suite& into );

}