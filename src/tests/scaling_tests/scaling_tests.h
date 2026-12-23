#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "graphics/scaling/scaling.h"
#include "stock/containers/list/list.h"

namespace tests {

	struct scaling_run {

		graphics::scaling_settings settings;
		graphics::scaling_eye eye;
		stock::list < double > spent;
		double still = 1.5;
		double drawn = 20.0;
		int32_t changes = 0;
		int32_t late = 0;

	};

	void scaling_frames ( scaling_run& run, int32_t count );

	void scaling_holds_a_rate ( check& report );

	void scaling_ignores_one_slow_frame ( check& report );

	void scaling_draws_fewer_pixels ( check& report );

	void scaling_enlarges_along_edges ( check& report );

	void scaling_tilt ( graphics::mesh_item& pane, float turn );

	double scaling_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b );

	void scaling_fills_in_over_frames ( check& report );

	void scaling_forgets_what_changed ( check& report );

	void scaling_keeps_fine_stripes ( check& report );

	void scaling_blurs_a_gathered_picture ( check& report );

	void scaling_comes_from_the_component ( check& report );

	void scaling_matches_on_the_graphics_card ( check& report );

	void scaling_tests ( suite& into );

}