#pragma once

#include "tests/suite/suite.h"
#include "workshop/hiding/hiding.h"

namespace tests {

	void hiding_follows_parents_and_filters ( check& report );

	void hiding_actions_toggle_and_are_kept ( check& report );

	void hiding_scene_views_skip_hidden_and_locked ( check& report );

	void hiding_hierarchy_shows_eye_and_lock ( check& report );

	void hiding_tests ( suite& into );

}