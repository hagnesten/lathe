#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "graphics/priming/priming.h"

#define PRIMING_TEST_FRAMES 3

namespace tests {

	struct priming_case {

		materials_case worn;
		graphics::prime_crew crew;
		int32_t frame = 0;
		int32_t ready = PRIMING_TEST_FRAMES;
		const char* later = nullptr;
		bool later_ready = false;
		int32_t made [ PRIMING_TEST_FRAMES ] = { };
		stock::text problem;

	};

	bool priming_write ( const priming_case& one );

	bool priming_begin ( check& report, priming_case& one );

	bool priming_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool priming_draw ( check& report, gpu::device on, priming_case& one, int32_t frames, stock::list < uint8_t >& pixels );

	void priming_draws_plainly_until_it_is_ready ( check& report );

	void priming_keeps_the_old_look_while_code_changes ( check& report );

	void priming_leaves_nothing_open ( check& report );

	void priming_makes_pipelines_on_the_graphics_card ( check& report );

	void priming_tests ( suite& into );

}