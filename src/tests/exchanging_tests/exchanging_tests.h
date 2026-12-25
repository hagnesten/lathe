#pragma once

#include "stock/strings/text/text.h"
#include "tests/suite/suite.h"
#include "tests/translating_tests/translating_tests.h"

namespace tests {

	bool exchanging_refuses ( translating_bench& bench, const char* line, const char* because, check& report );

	void exchanging_rules_match_their_formulas ( check& report );

	void exchanging_formulas_are_read_safely ( check& report );

	void exchanging_files_go_out_and_back_unchanged ( check& report );

	void exchanging_takes_what_a_translator_changed ( check& report );

	void exchanging_reads_files_of_other_programs ( check& report );

	void exchanging_says_what_is_wrong ( check& report );

	void disguising_shows_what_will_not_fit ( check& report );

	void exchanging_buttons_ask_for_a_file ( check& report );

	void exchanging_tests ( suite& into );

}