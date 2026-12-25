#pragma once

#include "tests/suite/suite.h"
#include "tests/cloth_tests/cloth_tests.h"
#include "tests/draping_tests/draping_tests.h"
#include "physics/soft/tailoring/tailoring.h"

namespace tests {

	bool tailoring_make ( const char* steps, physics::soft_form& of );

	lathe::text tailoring_text ( world::world& game, const char* letters );

	int32_t tailoring_count ( const physics::soft_form& of, physics::soft_held held );

	double tailoring_mass ( const physics::soft_form& of );

	void tailoring_steps_are_read_and_written ( check& report );

	void tailoring_steps_change_parts_of_a_sheet ( check& report );

	void tailoring_steps_run_again_on_another_model ( check& report );

	void tailoring_makes_models_finer ( check& report );

	void tailoring_holds_and_tears_where_the_steps_say ( check& report );

	void tailoring_firms_a_part_of_a_soft_body ( check& report );

	void tailoring_tests ( suite& into );

}