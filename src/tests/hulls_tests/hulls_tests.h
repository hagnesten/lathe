#pragma once

#include "tests/suite/suite.h"
#include "tests/lineup_tests/lineup_tests.h"
#include "graphics/hulls/hulls.h"

#define HULLS_TEST_SLACK 1
#define HULLS_TEST_SHEET 64
#define HULLS_TEST_CELLS 4

namespace tests {

	struct hulls_stage {

		lineup_bench bench;
		bool cuts = true;
		bool changes = false;
		int32_t frame = 0;
		bool cornered = false;

	};

	void hulls_sheet ( stock::list < uint8_t >& rgba, bool swapped );

	bool hulls_write ( const hulls_stage& stage, bool swapped );

	bool hulls_holds ( const graphics::sprite_hull& hull, float x, float y );

	float hulls_area ( const graphics::sprite_hull& hull );

	bool hulls_start ( check& report, hulls_stage& stage );

	bool hulls_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool hulls_shot ( check& report, hulls_stage& stage, gpu::device on, bool cuts, bool together, int32_t frames, stock::list < uint8_t >& pixels );

	int32_t hulls_differ ( const stock::list < uint8_t >& one, const stock::list < uint8_t >& other );

	void hulls_hold_all_that_is_seen ( check& report );

	void hulls_leave_clear_parts_out ( check& report );

	void hulls_draw_the_same_picture ( check& report );

	void hulls_follow_changed_files ( check& report );

	void hulls_are_a_setting ( check& report );

	void hulls_tests ( suite& into );

}