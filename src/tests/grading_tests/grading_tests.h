#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"
#include "image/cube/cube.h"

#define GRADING_TEST_SIZE 16
#define GRADING_TEST_ACROSS 48

namespace tests {

	struct grading_probe_case {

		float x = 0.0f;
		float light [ 3 ] = { };
		graphics::probe_state state = graphics::probe_state::NONE;
		int32_t frame = 0;

	};

	struct grading_case {

		stock::text root;
		graphics::grading_settings grading;
		float light [ 3 ] = { 0.0f, 0.0f, 0.0f };
		bool ramp = false;

	};

	bool grading_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool grading_draw ( check& report, gpu::device on, grading_case& one, stock::list < uint8_t >& pixels );

	bool grading_shows ( check& report, gpu::device on, grading_case& one, const int32_t* wanted, int32_t off, const char* what );

	bool grading_cube_write ( check& report, grading_case& one, const char* words );

	void grading_wheels_and_mixer_do_their_sums ( check& report );

	void grading_turns_colors_by_hue ( check& report );

	void grading_lamplight_turns_gray ( check& report );

	void grading_finds_the_white_of_a_light ( check& report );

	bool grading_probe_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void grading_reads_the_light_under_a_point ( check& report );

	void grading_tones_dark_and_bright_apart ( check& report );

	void grading_tables_change_colors ( check& report );

	void grading_tables_are_read_from_a_pack ( check& report );

	void grading_matches_on_the_graphics_card ( check& report );

	void grading_comes_from_the_camera ( check& report );

	void grading_cube_files_read ( check& report );

	void grading_broken_cube_files_say_where ( check& report );

	void grading_tests ( suite& into );

}