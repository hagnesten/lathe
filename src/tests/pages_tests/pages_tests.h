#pragma once

#include "tests/suite/suite.h"
#include "tests/lineup_tests/lineup_tests.h"

#define PAGES_TEST_PICTURES 40
#define PAGES_TEST_SPOTS 400
#define PAGES_TEST_SLACK 3

namespace tests {

	struct pages_stage {

		lineup_bench bench;
		bool pages = true;
		bool changes = false;
		int32_t frame = 0;
		int32_t draws = 0;
		int32_t paged = 0;

	};

	stock::text pages_name ( int32_t which );

	bool pages_picture ( const pages_stage& stage, int32_t which, int32_t width, int32_t height, uint32_t seed );

	bool pages_start ( check& report, pages_stage& stage );

	bool pages_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool pages_shot ( check& report, pages_stage& stage, gpu::device on, bool pages, bool together, int32_t frames, stock::list < uint8_t >& pixels );

	int32_t pages_differ ( const stock::list < uint8_t >& one, const stock::list < uint8_t >& other );

	void pages_never_overlap ( check& report );

	void pages_draw_many_pictures_in_one_call ( check& report );

	void pages_follow_changed_files ( check& report );

	void pages_are_a_setting ( check& report );

	bool pages_png ( const stock::text& root, const stock::text& name, int32_t width, int32_t height, uint32_t seed );

	bool pages_same_loaded ( const stock::text& one, const stock::text& other );

	void pages_ship_ready_made ( check& report );

	void pages_refuse_a_damaged_list ( check& report );

	void pages_tests ( suite& into );

}