#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/suite/suite.h"
#include "workshop/actions/actions.h"
#include "workshop/chopping/chopping.h"

namespace tests {

	struct chopping_bench {

		journal_bench bench;
		workshop::action_registry registry;
		workshop::action_context at;
		uint64_t wall = 0;

		chopping_bench ( );

		~chopping_bench ( );

		chopping_bench ( const chopping_bench& ) = delete;

		chopping_bench& operator = ( const chopping_bench& ) = delete;

		workshop::action_result act ( const char* action, const char* rest );

		int32_t pieces ( );

	};

	void chopping_is_done_by_actions ( check& report );

	void chopping_refuses_what_cuts_nothing ( check& report );

	void chopping_things_break_as_they_were_cut ( check& report );

	void chopping_is_picked_and_sliced_in_the_scene ( check& report );

	void chopping_lists_pieces_in_a_narrow_window ( check& report );

	void chopping_tests ( suite& into );

}