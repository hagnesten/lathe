#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "animation/skeletal/ragdolls/ragdolls.h"

namespace tests {

	bool dolls_bench_open ( check& report, figures_bench& made );

	workshop::action_result dolls_act ( figures_bench& made, const char* action, const char* rest );

	animation::ragdoll_plan dolls_plan ( check& report );

	animation::ragdoll_part dolls_part_of ( const animation::ragdoll_plan& plan, int32_t joint );

	void dolls_parts_change_with_their_mirror ( check& report );

	void dolls_refuse_what_no_ragdoll_can_have ( check& report );

	void dolls_parts_come_and_go ( check& report );

	void dolls_fit_the_skin_again ( check& report );

	void dolls_limits_are_drawn_where_they_hold ( check& report );

	void dolls_are_picked_and_dragged_in_the_scene ( check& report );

	void dolls_tests ( suite& into );

}