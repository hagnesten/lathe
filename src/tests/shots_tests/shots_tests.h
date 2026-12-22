#pragma once

#include "tests/guessing_tests/guessing_tests.h"

namespace tests {

	void a_shot_is_kept_by_the_player_and_the_server ( check& report );

	void a_shot_too_old_to_rewind_says_so ( check& report );

	void a_shot_that_differs_names_the_cause ( check& report );

	void a_shot_the_player_did_not_predict_is_asked_for ( check& report );

	void the_network_view_lists_and_picks_shots ( check& report );

	void shots_tests ( suite& into );

}