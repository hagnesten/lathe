#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void spanning_keeps_plain_lines_on_the_grid ( check& report );

	void spanning_follows_right_to_left_words ( check& report );

	void spanning_keeps_tabs_before_other_scripts ( check& report );

	void spanning_colors_every_letter_once ( check& report );

	void spanning_tests ( suite& into );

}