#pragma once

#include "tests/suite/suite.h"
#include "tests/lineup_tests/lineup_tests.h"

#define COARSE_TEST_STEP 2
#define COARSE_TEST_SCALE 8.0
#define COARSE_TEST_MARGIN 6

namespace tests {

	void coarse_look ( lineup_bench& bench, double x, bool coarse );

	bool coarse_draw ( lineup_bench& bench, gpu::device on, stock::list < uint8_t >& pixels );

	int32_t coarse_uneven ( const stock::list < uint8_t >& pixels, int32_t shift );

	int32_t coarse_moved ( const stock::list < uint8_t >& before, const stock::list < uint8_t >& after );

	void coarse_turned_art_keeps_to_the_pixels ( check& report );

	void coarse_scrolls_by_whole_screen_pixels ( check& report );

	void coarse_sheaves_and_pictures_look_alike ( check& report );

	void coarse_clear_views_blend_once ( check& report );

	void coarse_stencils_still_cut ( check& report );

	void coarse_tests ( suite& into );

}