#pragma once

#include "tests/suite/suite.h"
#include "content/checking/checking.h"
#include "tests/needs_tests/needs_tests.h"

#define FLAWS_LARGE 3221225472ll

namespace tests {

	int32_t flaws_count ( const stock::list < content::check_finding >& found, content::check_rule rule );

	bool flaws_has ( const stock::list < content::check_finding >& found, content::check_rule rule, const char* path, const char* words );

	void flaws_are_found_by_every_rule ( check& report );

	void flaws_open_only_what_changed ( check& report );

	void flaws_stop_a_ship_when_asked ( check& report );

	void flaws_name_letters_no_font_has ( check& report );

	void flaws_show_in_the_output_and_settings ( check& report );

	void flaws_name_the_size_of_large_files ( check& report );

	void flaws_tests ( suite& into );

}