#pragma once

#include "tests/suite/suite.h"
#include "tests/post_tests/post_tests.h"

namespace tests {

	struct steadying_case {

		post_case look;
		float pan = 0.0f;
		int32_t frame = 0;

	};

	struct steadying_error {

		float cover = 0.0f;
		float worst = 0.0f;
		float place = 0.0f;
		int32_t width = 0;

	};

	bool steadying_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool steadying_draw ( check& report, gpu::device on, float from, float pan, int32_t frames, int32_t way, stock::list < uint8_t >& pixels );

	float steadying_covered ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	float steadying_truth ( float aside, int32_t x, int32_t y );

	steadying_error steadying_measure ( const stock::list < uint8_t >& pixels, float aside );

	void steadying_places_fill_the_pixel ( check& report );

	void steadying_finds_where_a_point_was ( check& report );

	void steadying_gathers_an_edge ( check& report );

	void steadying_follows_a_moving_camera ( check& report );

	double steadying_apart ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b );

	void steadying_follows_what_moves ( check& report );

	void steadying_matches_on_the_graphics_card ( check& report );

	void steadying_tests ( suite& into );

}