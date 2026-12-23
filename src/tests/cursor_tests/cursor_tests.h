#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void the_mouse_is_held_while_it_turns_the_view ( check& report );

	void the_cursor_is_the_players_and_not_the_worlds ( check& report );

	void the_keyboard_player_decides_for_everyone_on_one_computer ( check& report );

	void a_shipped_game_takes_no_clicks_while_the_mouse_is_held ( check& report );

	void cursor_tests ( suite& into );

}