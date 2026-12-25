#pragma once

#include "play/minding/minding.h"
#include "play/session/session.h"
#include "tests/suite/suite.h"

namespace tests {

	bool minding_bench ( check& report, play::play_state& game, stock::text& folder );

	bool minding_sets ( play::play_state& game, lathe::choice_act act, const char* name, double number );

	bool minding_says ( play::play_state& game, const char* name, const char* words );

	double minding_number ( play::play_state& game, lathe::choice_act act, const char* name );

	void choices_come_back_in_the_next_session ( check& report );

	void choices_are_written_a_while_after_a_change ( check& report );

	void choices_refuse_what_cannot_be_kept ( check& report );

	void choices_read_past_damaged_lines ( check& report );

	void choices_are_shared_with_a_joined_game ( check& report );

	void only_frame_systems_take_choices ( check& report );

	void minding_tests ( suite& into );

}