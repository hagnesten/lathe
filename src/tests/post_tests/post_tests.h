#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"

#define POST_TESTS_SIZE 32

namespace tests {

	struct post_case {

		graphics::post_settings post;
		float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		bool ball = false;
		bool handle = false;
		bool tilted = false;
		bool dim = false;
		float aside = 0.0f;
		float rough = 0.5f;
		float metal = 0.0f;
		float ball_size = 0.3f;

	};

	bool post_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool post_draw ( check& report, gpu::device on, const post_case& one, stock::list < uint8_t >& pixels );

	int32_t post_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t channel );

	void post_tone_curves_bend_bright_light ( check& report );

	float post_hue ( const float* color );

	void post_bright_colors_keep_their_hue ( check& report );

	void post_tones_match_on_the_graphics_card ( check& report );

	void post_exposure_scales_light ( check& report );

	void post_shows_light_as_a_screen_does ( check& report );

	void post_bloom_spreads_bright_light ( check& report );

	void post_handles_skip_the_effects ( check& report );

	void post_settings_come_from_the_camera ( check& report );

	void post_smoothing_softens_only_edges ( check& report );

	void post_samples_weigh_an_edge_by_its_coverage ( check& report );

	void post_samples_match_on_the_graphics_card ( check& report );

	void post_sharpness_stays_between_its_neighbors ( check& report );

	void post_small_highlights_hold_steady ( check& report );

	void post_tests ( suite& into );

}