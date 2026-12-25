#pragma once

#include "tests/mixing_tests/mixing_tests.h"
#include "tests/suite/suite.h"

#define STILLING_TEST_WIDTH 96
#define STILLING_TEST_HEIGHT 54
#define STILLING_TEST_PATIENCE 300000000000ll

namespace tests {

	bool stilling_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool stilling_scene ( check& report, mixing_bench& made );

	void stilling_starts_shows_and_saves ( check& report );

	void stilling_ends_when_the_game_goes_on ( check& report );

	void stilling_show ( workshop::shell& made, float width );

	void stilling_bar_is_even ( check& report );

	void stilling_tests ( suite& into );

}