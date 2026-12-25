#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/window/telling/telling.h"
#include "tests/interface_tests/interface_tests.h"
#include "tests/suite/suite.h"

namespace tests {

	void screen_reader_sample ( stock::list < os::told >& out );

	void screen_reader_walks_the_tree ( check& report );

	void screen_reader_outlives_its_window ( check& report );

	void screen_reader_requests_reach_the_game ( check& report );

	void screen_reader_gets_its_answers ( check& report );

	void screen_reader_tests ( suite& into );

}