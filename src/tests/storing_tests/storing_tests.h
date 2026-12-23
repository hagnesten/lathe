#pragma once

#include "play/session/session.h"
#include "play/storing/storing.h"
#include "stock/strings/text/text.h"
#include "tests/suite/suite.h"

namespace tests {

	bool storing_bench ( check& report, play::play_state& game, stock::text& folder );

	bool storing_asks ( play::play_state& game, lathe::save_act act, const char* slot, const char* title );

	void games_keep_and_open_saves_between_ticks ( check& report );

	void games_see_their_saves_newest_first ( check& report );

	void saves_that_cannot_be_opened_are_refused_at_once ( check& report );

	void nothing_is_saved_while_the_past_is_played_again ( check& report );

	void only_frame_systems_take_saves ( check& report );

	void storing_tests ( suite& into );

}