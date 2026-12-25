#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"

#define FLASHING_TESTS_BARS 16

namespace tests {

	void flashing_checks_a_playing_game ( check& report );

	void flashing_says_when_and_where ( check& report );

	void flashing_tests ( suite& into );

}