#pragma once

#include "code/loader/host/host.h"
#include "tests/suite/suite.h"

namespace tests {

	struct tags_bench {

		lathe::entity crab;
		lathe::entity rock;
		lathe::entity first;
		int32_t foes = 0;
		int32_t walked = 0;
		bool crab_is_foe = false;
		bool rock_is_foe = false;
		int32_t step = 0;

	};

	extern tags_bench tags_seen;

	void tags_run ( lathe::context& at );

	void tags_have_plain_names ( check& report );

	void tags_come_back_with_a_world ( check& report );

	void tags_are_found_by_name_from_a_game ( check& report );

	void tags_are_listed_by_the_project_and_the_shipped_game ( check& report );

	void tags_are_made_and_given_in_the_editor ( check& report );

	void tags_tests ( suite& into );

}