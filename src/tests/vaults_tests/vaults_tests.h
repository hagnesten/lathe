#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define VAULTS_TESTS_SIZE 1500000

namespace tests {

	struct vault_bench {

		stock::text root;
		workshop::project ours;
		workshop::project theirs;
		workshop::action_registry registry;
		workshop::action_context mine;
		workshop::action_context other;

		~vault_bench ( );

	};

	bool vault_bench_start ( vault_bench& bench, check& report );

	void vault_bench_fill ( const stock::text& path, int32_t seed );

	bool vault_bench_same ( const stock::text& a, const stock::text& b );

	stock::text vault_bench_state ( vault_bench& bench, workshop::action_context& at );

	void vault_bench_pull ( const vault_bench& bench, const char* from, const char* to );

	void vault_marks_are_kept_with_a_file ( check& report );

	void vault_files_go_between_two_people ( check& report );

	void vault_changes_on_both_sides_are_told ( check& report );

	void vault_files_come_from_the_web ( check& report );

	void vault_damage_is_found_out ( check& report );

	void vault_works_behind_the_window ( check& report );

	void vaults_tests ( suite& into );

}