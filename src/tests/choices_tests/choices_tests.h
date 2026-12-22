#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/machining_tests/machining_tests.h"

namespace tests {

	extern const char* const choices_machine;

	void choices_land ( animator_stage& stage, float fall, float hurt );

	int32_t choices_now ( animator_stage& stage );

	bool choices_refused ( const char* state, const char* says );

	void clip_choices_play_the_first_that_holds ( check& report );

	void clip_choices_stay_until_the_state_is_left ( check& report );

	void clip_choices_rewind_and_are_sent ( check& report );

	void clip_choices_read_write_and_refuse ( check& report );

	void clip_choice_actions_edit_the_file_and_undo ( check& report );

	void state_machine_view_edits_clip_choices ( check& report );

	void choices_tests ( suite& into );

}