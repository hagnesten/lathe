#pragma once

#include "tests/suite/suite.h"
#include "sdk/lathe/lathe.h"

#define MOTIONS_PUNCH 4u

namespace tests {

	struct motions_bench {

		lathe::input_past past;
		lathe::input given;
		double step = 1.0 / 60.0;
		bool mirrored = false;

		void hold ( float x, float y, int32_t ticks );

		void press ( );

		void walk ( const char* ways, int32_t ticks );

	};

	void a_motion_then_a_button_is_a_move ( check& report );

	void a_slow_or_broken_motion_is_none ( check& report );

	void a_held_direction_charges_a_move ( check& report );

	void a_press_is_kept_until_it_can_be_used ( check& report );

	void a_motion_inside_one_tick_counts ( check& report );

	void a_long_match_of_presses_keeps_a_charge ( check& report );

	void motions_tests ( suite& into );

}