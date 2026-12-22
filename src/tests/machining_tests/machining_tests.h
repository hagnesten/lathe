#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "workshop/shell/shell.h"
#include "animation/skeletal/machines/machines.h"

#define MACHINING_TEST_WIDTH 1920.0f
#define MACHINING_TEST_HEIGHT 1080.0f

namespace tests {

	stock::text machining_file ( const figures_bench& made );

	const animation::machine* machining_kept ( );

	void machining_pointer ( workshop::shell& made, float x, float y, bool down, bool shift );

	const gui::node* machining_view ( const workshop::shell& made );

	void machine_actions_edit_the_file_and_undo ( check& report );

	void machine_actions_refuse_what_would_break_it ( check& report );

	void state_machine_view_moves_and_connects_states ( check& report );

	void animation_view_shows_3d_clips_and_scrubs ( check& report );

	void animation_view_places_events_and_marks ( check& report );

	void spread_view_moves_clips_and_tries_values ( check& report );

	void state_machine_view_follows_the_playing_character ( check& report );

	void inspector_lists_machine_parameters_by_name ( check& report );

	int32_t inspector_rows ( const workshop::shell& shell, float& least, float& most );

	void inspector_rows_are_one_height_and_brief_in_play ( check& report );

	void hand_edited_machines_are_read_again ( check& report );

	void machining_tests ( suite& into );

}