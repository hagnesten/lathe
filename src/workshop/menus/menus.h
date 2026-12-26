#pragma once

#include "workshop/shell/shell.h"

namespace workshop {

	void shell_menu_names ( const shell& made, stock::list < stock::text >& out );

	void shell_menu_entries ( const shell& made, const stock::text& top, stock::list < menu_entry >& out );

	gui::glyph shell_action_glyph ( const action_definition& one, const stock::text& choice );

	void shell_menu_titles ( shell& made );

	void shell_menu_drop ( shell& made );

	bool shell_menu_below ( const menu_entry& one, const stock::text& path, stock::text& child );

	stock::text shell_menu_inside ( const stock::text& path, const stock::text& child );

	int32_t shell_menu_level ( shell& made, const stock::list < menu_entry >& entries, const stock::text& path, float left, float x, float top );

	void shell_menu_pick ( shell& made, const menu_entry& entry );

	void shell_context_menu ( shell& made );

}