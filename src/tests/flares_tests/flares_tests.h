#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	bool flares_begin ( check& report, materials_case& one );

	graphics::flare_item flares_plain ( float across, float up, float away );

	int32_t flares_red ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	void flares_glow_where_the_light_is ( check& report );

	void flares_lie_through_the_middle ( check& report );

	void flares_hide_behind_things ( check& report );

	void flares_come_from_bright_parts ( check& report );

	void flares_come_from_the_components ( check& report );

	void flares_match_on_the_graphics_card ( check& report );

	void flares_tests ( suite& into );

}