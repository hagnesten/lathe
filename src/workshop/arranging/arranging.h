#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define ARRANGING_EXTENSION ".workspace"
#define ARRANGING_FOLDER "workspaces"
#define ARRANGING_LAST "last.workspace"
#define ARRANGING_ZOOMS 11
#define ARRANGING_ZOOM_SAME 5
#define ARRANGING_WINDOW_MINIMIZE 1
#define ARRANGING_WINDOW_MAXIMIZE 2
#define ARRANGING_WINDOW_CLOSE 3
#define ARRANGING_WINDOW_AGAIN 4
#define ARRANGING_THEME_SYSTEM 0
#define ARRANGING_THEME_DARK 1
#define ARRANGING_THEME_LIGHT 2
#define ARRANGING_OUTPUTS 4
#define ARRANGING_STEP_LEAST 0.001
#define ARRANGING_STEP_MOST 1000.0

namespace workshop {

	void arranging_register ( action_registry& registry );

	bool arranging_show ( action_context& at, const action_values& given, action_result& out );

	const char* arranging_output_name ( int32_t from );

	bool arranging_output ( action_context& at, const action_values& given, action_result& out );

	bool arranging_close ( action_context& at, const action_values& given, action_result& out );

	bool arranging_move ( action_context& at, const action_values& given, action_result& out );

	bool arranging_detach ( action_context& at, const action_values& given, action_result& out );

	bool arranging_attach ( action_context& at, const action_values& given, action_result& out );

	float arranging_number ( const char* words );

	bool arranging_use ( action_context& at, const action_values& given, action_result& out );

	bool arranging_save ( action_context& at, const action_values& given, action_result& out );

	bool arranging_reset ( action_context& at, const action_values& given, action_result& out );

	bool arranging_zoom_in ( action_context& at, const action_values& given, action_result& out );

	bool arranging_zoom_out ( action_context& at, const action_values& given, action_result& out );

	bool arranging_zoom_reset ( action_context& at, const action_values& given, action_result& out );

	bool arranging_zoom_step ( action_context& at, int32_t way, action_result& out );

	bool arranging_tool_move ( action_context& at, const action_values& given, action_result& out );

	bool arranging_tool_turn ( action_context& at, const action_values& given, action_result& out );

	bool arranging_tool_size ( action_context& at, const action_values& given, action_result& out );

	bool arranging_tool_sides ( action_context& at, const action_values& given, action_result& out );

	bool arranging_tool ( action_context& at, handle_tool tool, action_result& out );

	bool arranging_tool_axes ( action_context& at, const action_values& given, action_result& out );

	bool arranging_tool_snap ( action_context& at, const action_values& given, action_result& out );

	bool arranging_scene_cuts ( action_context& at, const action_values& given, action_result& out );

	bool arranging_frame ( action_context& at, const action_values& given, action_result& out );

	bool arranging_minimize ( action_context& at, const action_values& given, action_result& out );

	bool arranging_maximize ( action_context& at, const action_values& given, action_result& out );

	bool arranging_quit ( action_context& at, const action_values& given, action_result& out );

	bool arranging_again ( action_context& at, const action_values& given, action_result& out );

	bool arranging_window ( action_context& at, int32_t wanted, const char* said, action_result& out );

	bool arranging_theme ( action_context& at, const action_values& given, action_result& out );

	bool arranging_component ( action_context& at, const action_values& given, action_result& out );

	int32_t arranging_theme_find ( const char* name );

	const char* arranging_theme_name ( int32_t theme );

	bool arranging_file ( const action_context& at, const char* name, stock::text& path, stock::text& why );

	bool arranging_load ( const stock::text& path, dock_layout& out, stock::text& why );

	bool arranging_keep ( const stock::text& path, const dock_layout& layout, stock::text& why );

	bool arranging_folder ( stock::text& out );

	bool arranging_last_file ( stock::text& out );

}