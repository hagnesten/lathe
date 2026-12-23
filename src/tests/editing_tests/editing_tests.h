#pragma once

#include "tests/suite/suite.h"
#include "program/editing/editing.h"

namespace tests {

	double editing_x ( const play::play_state& play, uint64_t id );

	void editing_swaps_new_code_while_playing ( check& report );

	void editing_opens_a_project_from_the_start_page ( check& report );

	void editing_start_page_keeps_workspace_and_shortcuts ( check& report );

	void editing_opens_another_scene ( check& report );

	void editing_leaves_nothing_of_the_last_project ( check& report );

	void editing_asks_about_a_changed_scene_before_another_project ( check& report );

	void editing_tests ( suite& into );

}