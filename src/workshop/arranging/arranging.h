#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define ARRANGING_EXTENSION ".workspace"
#define ARRANGING_FOLDER "workspaces"
#define ARRANGING_LAST "last.workspace"
#define ARRANGING_ZOOMS 11
#define ARRANGING_ZOOM_SAME 5

namespace workshop {

	void arranging_register ( action_registry& registry );

	action_argument arranging_view_argument ( const char* name, const char* tip );

	bool arranging_show ( action_context& at, const action_values& given, action_result& out );

	bool arranging_close ( action_context& at, const action_values& given, action_result& out );

	bool arranging_move ( action_context& at, const action_values& given, action_result& out );

	bool arranging_use ( action_context& at, const action_values& given, action_result& out );

	bool arranging_save ( action_context& at, const action_values& given, action_result& out );

	bool arranging_zoom_in ( action_context& at, const action_values& given, action_result& out );

	bool arranging_zoom_out ( action_context& at, const action_values& given, action_result& out );

	bool arranging_zoom_reset ( action_context& at, const action_values& given, action_result& out );

	bool arranging_zoom_step ( action_context& at, int32_t way, action_result& out );

	bool arranging_tool_move ( action_context& at, const action_values& given, action_result& out );

	bool arranging_tool_turn ( action_context& at, const action_values& given, action_result& out );

	bool arranging_tool_size ( action_context& at, const action_values& given, action_result& out );

	bool arranging_tool ( action_context& at, handle_tool tool, action_result& out );

	bool arranging_frame ( action_context& at, const action_values& given, action_result& out );

	bool arranging_file ( const action_context& at, const char* name, stock::text& path, stock::text& why );

	bool arranging_load ( const stock::text& path, dock_layout& out, stock::text& why );

	bool arranging_keep ( const stock::text& path, const dock_layout& layout, stock::text& why );

	bool arranging_folder ( stock::text& out );

	bool arranging_last_file ( stock::text& out );

}