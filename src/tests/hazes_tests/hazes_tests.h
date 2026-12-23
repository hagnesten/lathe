#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

#define HAZES_TEST_STEPS 20000

namespace tests {

	bool hazes_begin ( check& report, materials_case& one );

	int32_t hazes_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	void hazes_say ( check& report, const char* what, int32_t seen, double light, int32_t room );

	graphics::mist_item hazes_box ( float half, float density );

	void hazes_fill_with_sunlight ( check& report );

	void hazes_hold_shadows ( check& report );

	void hazes_glow_around_lamps ( check& report );

	void hazes_keep_edges ( check& report );

	void hazes_gather_in_mists ( check& report );

	void hazes_come_from_the_components ( check& report );

	void hazes_match_on_the_graphics_card ( check& report );

	void hazes_tests ( suite& into );

}