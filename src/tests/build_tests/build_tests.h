#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

namespace tests {

	void build_skipped ( const char* test, const char* why );

	void build_tools_skipped ( const char* test );

	bool build_write ( const stock::text& root, const char* relative, const char* content );

	void tools_search_follows_the_order ( check& report );

	void tools_are_found_on_path ( check& report );

	void tools_read_the_visual_studio_setup_file ( check& report );

	void tools_found_here_report_their_versions ( check& report );

	void build_tests ( suite& into );

}