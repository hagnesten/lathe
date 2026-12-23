#pragma once

#include "tests/suite/suite.h"
#include "input/actions/actions.h"
#include "input/maps/maps.h"

namespace tests {

	const char* actions_sample_map ( );

	bool actions_load ( input::action_map& out );

	void actions_press ( input::device_frame& frame, const char* key, bool down );

	void actions_read_and_write_back ( check& report );

	void actions_refuse_broken_lines ( check& report );

	void actions_sample_sticks_axes_and_buttons ( check& report );

	void actions_press_hold_and_tap ( check& report );

	void actions_follow_chords_and_contexts ( check& report );

	void actions_fill_the_input_resource ( check& report );

	void actions_give_axes_by_number ( check& report );

	void a_context_above_takes_its_controls_away ( check& report );

	void actions_tests ( suite& into );

}