#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/containers/list/list.h"

namespace tests {

	bool traced_begin ( check& report, materials_case& one );

	bool traced_floor ( const materials_case& one, const char* rough );

	const uint8_t* traced_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	double traced_light ( const stock::list < uint8_t >& pixels );

	void traced_mirrors_show_what_is_behind_the_camera ( check& report );

	void traced_mirrors_keep_to_their_limits ( check& report );

	void traced_mirrors_follow_layers ( check& report );

	void traced_mirrors_shade_what_they_show ( check& report );

	void traced_mirrors_spread_on_rough_floors ( check& report );

	void traced_mirrors_leave_no_trail ( check& report );

	void traced_mirrors_match_on_the_graphics_card ( check& report );

	void traced_tests ( suite& into );

}