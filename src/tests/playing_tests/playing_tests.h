#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"

namespace tests {

	float playing_move_x ( const play::play_state& state );

	void playing_runs_through_actions ( check& report );

	void playing_holds_actions_like_a_player ( check& report );

	void playing_answers_over_mcp ( check& report );

	double playing_x ( const play::play_state& state, uint64_t id );

	void playing_rewinds_and_plays_on ( check& report );

	void playing_sets_values_and_replays_them ( check& report );

	void playing_swaps_code_and_plays_on ( check& report );

	void playing_takes_pictures ( check& report );

	void playing_records_and_checks_replays ( check& report );

	void playing_tests ( suite& into );

}