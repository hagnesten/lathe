#pragma once

#include "program/editing/editing.h"

namespace program {

	void editing_maker_browse ( workshop::shell& made, os::window* shown, const stock::text& kind );

	void editing_keys_browse ( workshop::shell& made, os::window* shown, bool import );

	void editing_texts_browse ( workshop::shell& made, os::window* shown, const stock::text& wanted );

	void editing_settings_browse ( doing_state& state, workshop::shell& made, os::window* shown );

	void editing_export_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_ship_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_body_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_outfit_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_mixer_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_rule_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_turned_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_material_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_tree_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_tiles_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_graph_browse ( const doing_state& state, workshop::shell& made, os::window* shown );

	void editing_profile_browse ( doing_state& state, workshop::shell& made, os::window* shown );

}