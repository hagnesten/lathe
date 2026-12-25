#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/stepping/stepping.h"

namespace tests {

	struct soft_step_bench {

		journal_bench bench;
		workshop::action_registry registry;
		workshop::action_context at;
		uint64_t cloth = 0;

		soft_step_bench ( );

		~soft_step_bench ( );

		soft_step_bench ( const soft_step_bench& ) = delete;

		soft_step_bench& operator = ( const soft_step_bench& ) = delete;

		workshop::action_result act ( const char* action, const char* rest );

	};

	void soft_step_is_done_by_actions ( check& report );

	void soft_step_refuses_what_does_nothing ( check& report );

	void soft_step_is_shown_in_a_view ( check& report );

	void soft_step_tests ( suite& into );

}