#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "graphics/fogs/fogs.h"
#include "stock/containers/list/list.h"

#define FOGS_TEST_STEPS 40000

namespace tests {

	bool fogs_begin ( check& report, materials_case& one );

	double fogs_summed ( const graphics::fog_state& fog, double climb, double reach );

	int32_t fogs_shown ( double light );

	int32_t fogs_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	void fogs_say ( check& report, const char* what, int32_t seen, int32_t expected );

	bool fogs_lamp ( check& report, materials_case& one );

	void fogs_thicken_with_distance ( check& report );

	void fogs_thin_with_height ( check& report );

	void fogs_glow_toward_the_sun ( check& report );

	void fogs_dim_light_that_is_added ( check& report );

	void fogs_come_from_the_component ( check& report );

	void fogs_match_on_the_graphics_card ( check& report );

	void fogs_soften_lights_inside_them ( check& report );

	void fogs_keep_an_even_view_even ( check& report );

	void fogs_soften_the_same_on_the_graphics_card ( check& report );

	void fogs_tests ( suite& into );

}