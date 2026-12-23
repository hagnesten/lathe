#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "models/finishing/finishing.h"

#define FINISHES_TEST_FRAMES 6

namespace tests {

	struct finishes_case {

		materials_case drawn;
		stock::name shown [ FINISHES_TEST_FRAMES ];
		int64_t budget = 0;
		int64_t most = 0;
		int32_t baked = 0;

	};

	models::finishing finishes_asked ( const char* paint );

	bool finishes_ready ( check& report, materials_case& one );

	bool finishes_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool finishes_run ( check& report, gpu::device on, finishes_case& one, int32_t frames, stock::list < uint8_t >& pixels );

	void finishes_names_hold_what_they_are_made_of ( check& report );

	void finishes_cover_and_wear_off ( check& report );

	void finishes_differ_by_seed ( check& report );

	void finishes_carry_stickers ( check& report );

	void finishes_are_painted_once_and_kept_in_a_budget ( check& report );

	void finishes_leave_nothing_when_half_made ( check& report );

	void finishes_follow_their_files ( check& report );

	void finishes_come_from_entities ( check& report );

	void finishes_match_on_the_graphics_card ( check& report );

	void finishes_tests ( suite& into );

}