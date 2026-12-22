#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/containers/list/list.h"

namespace tests {

	bool mirrors_begin ( check& report, materials_case& one );

	int32_t mirrors_row ( float along );

	const uint8_t* mirrors_at ( const stock::list < uint8_t >& pixels, int32_t x, float along );

	void mirrors_show_what_stands_on_the_floor ( check& report );

	void mirrors_cross_what_is_hidden ( check& report );

	void mirrors_follow_the_camera ( check& report );

	void mirrors_come_from_the_component ( check& report );

	void mirrors_match_on_the_graphics_card ( check& report );

	void mirrors_tests ( suite& into );

}