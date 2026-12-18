#pragma once

#include "tests/suite/suite.h"
#include "samples/ember/arena/arena.h"

#define EMBER_TEST_SEED 5
#define EMBER_TEST_TICKS_MOST 108000
#define EMBER_TEST_WIDTH 320
#define EMBER_TEST_HEIGHT 180
#define EMBER_TEST_HASH 0xCB4DA9765166D055ull

namespace tests {

	uint64_t ember_run_pilot ( uint64_t seed, int32_t ticks );

	void ember_arena_is_deterministic ( check& report );

	void ember_rules_hold ( check& report );

	void ember_random_input_keeps_the_arena_sane ( check& report );

	void ember_replay_round_trips ( check& report );

	void ember_replay_refuses_damaged_files ( check& report );

	void ember_sounds_are_made_by_code ( check& report );

	void ember_events_play_through_the_mixer ( check& report );

	void ember_pads_steer_dash_and_pick ( check& report );

	void ember_draws_on_the_reference ( check& report );

	void ember_tests ( suite& into );

}