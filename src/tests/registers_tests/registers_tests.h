#pragma once

#include "tests/suite/suite.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "code/compile/back/machine/machine.h"

namespace tests {

	bool registers_settled ( const back_program& program, const char* name, bool brief, code::machine_function& out );

	int32_t registers_slots_used ( code::machine_function& made, bool in_loops );

	void values_outside_a_loop_leave_it_alone ( check& report );

	void results_of_a_loop_are_stored_behind_it ( check& report );

	void crowded_loops_keep_every_value ( check& report );

	void brief_settling_leaves_no_value_behind ( check& report );

	void copies_give_way_to_their_source ( check& report );

	void addresses_made_again_in_a_loop_have_a_register ( check& report );

	void registers_tests ( suite& into );

}