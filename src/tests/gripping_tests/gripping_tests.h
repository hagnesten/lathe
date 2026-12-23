#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void shakes_fade_and_the_strongest_is_felt ( check& report );

	void a_shake_reaches_the_pad_and_stops ( check& report );

	void a_wheel_pulls_until_the_game_stops_asking ( check& report );

	void a_game_turns_contexts_off_and_reads_actions_by_name ( check& report );

	void a_game_reads_keys_and_pads_raw_and_dresses_the_pad ( check& report );

	void gripping_tests ( suite& into );

}