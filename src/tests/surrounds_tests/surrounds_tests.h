#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

#define SURROUNDS_TEST_ROOM 4.0f
#define SURROUNDS_TEST_FRAMES 8

namespace tests {

	struct surrounds_case {

		materials_case one;
		uint32_t sees [ SURROUNDS_TEST_FRAMES ] = { };
		int64_t drawn [ SURROUNDS_TEST_FRAMES ] = { };

	};

	bool surrounds_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool surrounds_begin ( check& report, materials_case& one );

	graphics::mesh_item surrounds_wall ( const char* material, int32_t axis, float side );

	graphics::surround_item surrounds_box ( float half );

	int32_t surrounds_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t channel );

	void surrounds_show_walls_in_mirrors ( check& report );

	void surrounds_light_by_walls ( check& report );

	void surrounds_end_at_their_box ( check& report );

	void surrounds_reach_the_walls_they_fit ( check& report );

	void surrounds_look_again_when_lights_change ( check& report );

	void surrounds_look_again_for_other_layers ( check& report );

	void surrounds_come_from_the_components ( check& report );

	void surrounds_match_on_the_graphics_card ( check& report );

	void surrounds_tests ( suite& into );

}