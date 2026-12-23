#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

#define NEEDS_ROUNDS 500

namespace tests {

	struct needs_bench {

		stock::text root;
		stock::text game;
		stock::text project_file;

		~needs_bench ( );

	};

	bool needs_make ( needs_bench& bench, check& report );

	void needs_find_names_in_every_kind_of_file ( check& report );

	void needs_reach_what_animates_a_character ( check& report );

	void needs_follow_sets_tones_and_scores ( check& report );

	void needs_read_only_what_changed ( check& report );

	void needs_take_names_out_of_any_bytes ( check& report );

	void needs_actions_list_uses_and_gaps ( check& report );

	stock::text needs_text ( const needs_bench& bench, const char* path );

	void needs_replace_one_file_with_another ( check& report );

	void needs_replace_what_a_material_uses ( check& report );

	void needs_replace_from_the_inspector ( check& report );

	void needs_show_in_the_inspector_and_the_search ( check& report );

	void needs_tests ( suite& into );

}