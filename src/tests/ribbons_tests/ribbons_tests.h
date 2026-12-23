#pragma once

#include "tests/suite/suite.h"
#include "play/ribbons/ribbons.h"

#define RIBBONS_TEST_ROUNDS 200

namespace tests {

	float ribbons_area ( const stock::list < play::ribbon_corner >& corners );

	bool ribbons_looks_inside ( const stock::list < play::ribbon_corner >& corners );

	void ribbons_edges_repeat_along_the_line ( check& report );

	void ribbons_fill_covers_the_inside_once ( check& report );

	void ribbons_follow_the_outline_drawn ( check& report );

	void ribbons_round_outlines_pass_their_points ( check& report );

	void ribbons_types_match_the_sdk ( check& report );

	void ribbons_tests ( suite& into );

}