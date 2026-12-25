#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/containers/list/list.h"

namespace tests {

	bool focusing_begin ( check& report, materials_case& one );

	void focusing_place ( graphics::mesh_item& pane, float x, float away, float wide, float high );

	double focusing_light ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	void focusing_blurs_as_a_lens_does ( check& report );

	void focusing_leaves_what_is_in_focus ( check& report );

	double focusing_light_about ( const stock::list < uint8_t >& pixels, int32_t size, int32_t x, int32_t y );

	void focusing_spreads_far_lights_into_discs ( check& report );

	void focusing_softens_what_is_near_over_what_is_sharp ( check& report );

	void focusing_softens_what_is_near_over_what_is_less_near ( check& report );

	void focusing_comes_from_the_component ( check& report );

	void focusing_matches_on_the_graphics_card ( check& report );

	void focusing_tests ( suite& into );

}