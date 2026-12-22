#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void shell_start_page_opens_and_makes_projects ( check& report );

	void shell_start_page_makes_a_project_on_enter ( check& report );

	void shell_start_page_groups_searches_and_pins ( check& report );

	void shell_file_menu_opens_projects ( check& report );

	void shell_start_tests ( suite& into );

}