#pragma once

#include "stock/strings/text/text.h"
#include "tests/suite/suite.h"
#include "tests/online_tests/online_tests.h"
#include "world/replays/replays.h"

namespace tests {

	int32_t repeating_entry ( lathe::registry* into );

	void repeating_removes ( world::system_context& context );

	int32_t repeating_changed ( lathe::registry* into );

	void repeating_shifts ( world::system_context& context );

	bool repeating_played ( check& report, world::world_replay& tape, match::match_game& game );

	void a_recorded_match_can_be_run_again ( check& report );

	void a_match_run_again_tells_where_it_differs ( check& report );

	void damaged_causes_are_refused ( check& report );

	void repeating_tests ( suite& into );

}