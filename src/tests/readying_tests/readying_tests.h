#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"
#include "play/session/session.h"

#define READYING_TEST_MATERIALS 6

namespace tests {

	struct readying_case {

		materials_case worn;
		play::play_state game;
		world::world kept;
		bool readies = true;
		bool creased = false;
		bool mixed = false;
		int32_t frame = 0;
		stock::list < int32_t > made;

	};

	extern const char* const readying_materials [ READYING_TEST_MATERIALS ];

	bool readying_open ( check& report, readying_case& one );

	bool readying_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	int32_t readying_run ( check& report, gpu::device on, bool readies, bool creased, bool mixed );

	void readying_look ( check& report, gpu::device on );

	void readying_leaves_nothing_to_make_in_play ( check& report );

	void readying_leaves_nothing_on_the_graphics_card ( check& report );

	void readying_finds_what_a_game_may_draw ( check& report );

	void readying_tests ( suite& into );

}