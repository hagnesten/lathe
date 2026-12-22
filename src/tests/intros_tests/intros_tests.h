#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void intros_are_kept_by_projects_and_games ( check& report );

	void intros_play_before_the_game ( check& report );

	void intros_ship_with_the_game ( check& report );

	void intros_are_set_in_the_settings ( check& report );

	void intros_tests ( suite& into );

}