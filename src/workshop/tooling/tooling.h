#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define TOOLING_EXTENSION ".toolbar"
#define TOOLING_FOLDER "toolbars"
#define TOOLING_LAST "last"
#define TOOLING_MOST 40
#define TOOLING_FILE_VERSION 1

namespace workshop {

	struct tool_button {

		stock::text line;
		bool right = false;
		bool words = false;

	};

	struct tool_bar {

		stock::text name;
		stock::list < tool_button > buttons;
		bool settled = false;

	};

	void tooling_register ( action_registry& registry );

	void tooling_standard ( tool_bar& out );

	stock::text tooling_action ( const stock::text& line );

	stock::text tooling_choice ( const stock::text& line );

	int32_t tooling_find ( const tool_bar& in, const char* line );

	bool tooling_runs ( const action_definition& one, const stock::text& line, stock::text& why );

	bool tooling_has ( action_context& at, action_result& out );

	bool tooling_file ( const action_context& at, const char* name, stock::text& path, stock::text& why );

	bool tooling_load ( const stock::text& path, tool_bar& out, stock::text& why );

	bool tooling_save ( const stock::text& path, const tool_bar& bar, stock::text& why );

	bool tooling_folder ( stock::text& out );

	void tooling_names ( const stock::text& folder, stock::list < stock::text >& out );

	bool tooling_settle ( action_context& at, action_result& out );

	bool tooling_add ( action_context& at, const action_values& given, action_result& out );

	bool tooling_remove ( action_context& at, const action_values& given, action_result& out );

	bool tooling_move ( action_context& at, const action_values& given, action_result& out );

	bool tooling_use ( action_context& at, const action_values& given, action_result& out );

	bool tooling_keep ( action_context& at, const action_values& given, action_result& out );

	bool tooling_reset ( action_context& at, const action_values& given, action_result& out );

}