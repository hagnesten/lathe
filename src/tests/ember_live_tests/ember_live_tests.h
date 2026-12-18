#pragma once

#include "tests/suite/suite.h"
#include "samples/ember/live/live.h"

#define EMBER_LIVE_TICKS 1800

namespace tests {

	bool ember_live_copy ( const stock::text& from, const stock::text& to );

	bool ember_live_ready ( const char* test, stock::text& root, stock::text& modules, stock::text& out );

	bool ember_live_swap_text ( const stock::text& path, const char* before, const char* after );

	int32_t ember_live_number ( const ember::live_game& state, const char* field );

	void ember_modules_replay_identically ( check& report );

	void ember_modules_change_while_running ( check& report );

	void ember_live_tests ( suite& into );

}