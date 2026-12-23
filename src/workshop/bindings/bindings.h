#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "input/maps/maps.h"
#include "workshop/actions/actions.h"

#define BINDINGS_FILE "game.actions"
#define BINDINGS_CONTEXTS_MOST 64
#define BINDINGS_ACTIONS_MOST 1024

namespace workshop {

	struct bindings_edit {

		stock::text path;
		stock::text before;
		input::action_map made;

	};

	struct bindings_sheet {

		stock::text path;
		int64_t stamp = -1;
		int64_t size = -1;
		bool ready = false;
		stock::text problem;
		input::action_map file;
		stock::text action;
		stock::text context;
		bool devices = false;

	};

	void bindings_register ( action_registry& registry );

	void bindings_look ( bindings_sheet& sheet, const project* game );

	bool bindings_play ( const project* game, play::play_state& play, stock::text& why );

	bool bindings_write ( const stock::text& path, const stock::text& text, stock::text& why );

	bool bindings_open ( const action_context& at, bindings_edit& out, stock::text& why );

	bool bindings_store ( action_context& at, const bindings_edit& edit, const char* title, action_result& out );

	bool bindings_named ( const char* name, const char* what, stock::text& why );

	int32_t bindings_action ( const bindings_edit& edit, const char* name, stock::text& why );

	int32_t bindings_context ( const bindings_edit& edit, const char* name, stock::text& why );

	bool bindings_use ( const input::action_map& map, const char* use, input::action& one, stock::text& why );

	bool bindings_words ( const input::action& one, const char* words, input::binding& out, stock::text& why );

	stock::text bindings_said ( const input::action& one, const input::binding& bound );

	bool bindings_create ( action_context& at, const action_values& given, action_result& out );

	bool bindings_players ( action_context& at, const action_values& given, action_result& out );

	bool bindings_context_add ( action_context& at, const action_values& given, action_result& out );

	bool bindings_context_set ( action_context& at, const action_values& given, action_result& out );

	void bindings_context_move ( input::action_map& map, int32_t from, int32_t to );

	bool bindings_context_remove ( action_context& at, const action_values& given, action_result& out );

	bool bindings_action_add ( action_context& at, const action_values& given, action_result& out );

	bool bindings_action_set ( action_context& at, const action_values& given, action_result& out );

	bool bindings_action_remove ( action_context& at, const action_values& given, action_result& out );

	bool bindings_bind ( action_context& at, const action_values& given, action_result& out );

	bool bindings_unbind ( action_context& at, const action_values& given, action_result& out );

}