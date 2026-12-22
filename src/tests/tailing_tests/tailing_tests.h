#pragma once

#include "tests/suite/suite.h"
#include "ship/bundle/bundle.h"
#include "stock/strings/text/text.h"

#define TAILING_HERO "0f1e2d3c4b5a69780011223344556677"

namespace tests {

	bool tailing_ship ( check& report, const char* name, stock::text& root, ship::ship_result& made, const char* part = nullptr );

	void following_stands_in_for_packed_files ( check& report );

	void tailing_reloads_a_shipped_game ( check& report );

	void tailing_tests ( suite& into );

}