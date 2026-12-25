#pragma once

#include "tests/suite/suite.h"
#include "graphics/canvas/canvas.h"
#include "graphics/readying/readying.h"
#include "tests/airs_tests/airs_tests.h"

#define COVERING_ROWS 114

namespace tests {

	struct covering_row {

		const char* entry = nullptr;
		const char* test = nullptr;

	};

	struct covering_case {

		graphics::ready_wish wish;
		airs_case scene;
		stock::text root;
		stock::list < stock::text > entries;
		bool ready = false;

	};

	extern const covering_row covering_rows [ COVERING_ROWS ];

	int32_t covering_find ( const char* entry );

	void covering_collect ( gpu::device on, stock::list < stock::text >& out );

	bool covering_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void covering_every_shader_has_a_card_test ( check& report );

	bool covering_flat_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool covering_flat_draw ( check& report, gpu::device on, stock::list < uint8_t >* pixels );

	void covering_flat_pictures_match_on_the_graphics_card ( check& report );

	bool covering_slices_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void covering_slices_match_on_the_graphics_card ( check& report );

	void covering_tests ( suite& into );

}