#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	bool clouds_begin ( check& report, materials_case& one );

	int32_t clouds_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	int32_t clouds_covered ( const stock::list < uint8_t >& pixels );

	bool clouds_even ( check& report, materials_case& one, float& shape );

	void clouds_shapes_are_even_and_repeat ( check& report );

	void clouds_fill_the_share_of_the_sky_asked_for ( check& report );

	void clouds_stand_where_the_layer_is ( check& report );

	void clouds_hide_what_is_inside_them ( check& report );

	void clouds_are_as_bright_as_the_sky_around ( check& report );

	void clouds_are_brighter_on_the_sunny_side ( check& report );

	void clouds_shade_what_is_below ( check& report );

	void clouds_fade_into_fog ( check& report );

	void clouds_come_from_the_component ( check& report );

	void clouds_match_on_the_graphics_card ( check& report );

	void clouds_tests ( suite& into );

}