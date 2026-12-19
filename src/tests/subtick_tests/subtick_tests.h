#pragma once

#include "tests/suite/suite.h"

#define SUBTICK_LENGTH 15625000ll

namespace tests {

	void subtick_events_land_in_their_ticks ( check& report );

	void play_ticks_fill_sub_tick_events ( check& report );

	void replays_keep_sub_tick_events ( check& report );

	void input_commands_carry_sub_tick_events ( check& report );

	void lag_compensation_rewinds_to_the_fraction ( check& report );

	void subtick_tests ( suite& into );

}