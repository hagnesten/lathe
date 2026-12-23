#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	bool decals_begin ( check& report, materials_case& one );

	graphics::decal_item decals_red ( float across, float up, float deep );

	void decals_say ( check& report, const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t red, int32_t green, int32_t blue, const char* what );

	void decals_cover_what_is_inside_their_box ( check& report );

	void decals_fade_with_depth_and_angle ( check& report );

	void decals_lie_in_order_and_the_right_way_round ( check& report );

	void decals_keep_the_smooth_normals_under_them ( check& report );

	void decals_wear_materials_with_code ( check& report );

	void decals_follow_their_component ( check& report );

	void decals_match_on_the_graphics_card ( check& report );

	void decals_tests ( suite& into );

}