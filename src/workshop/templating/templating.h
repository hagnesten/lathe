#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define TEMPLATING_BUILTIN 3
#define TEMPLATING_FOLDER "templates"

namespace workshop {

	struct action_registry;

	struct action_context;

	struct action_values;

	struct action_result;

	struct scene_template {

		stock::text name;
		stock::text about;
		stock::text path;
		int32_t builtin = -1;

	};

	void templating_register ( action_registry& registry );

	const char* templating_builtin_text ( int32_t which );

	stock::text templating_folder ( const stock::text& project_folder );

	void templating_list ( const stock::text& project_folder, stock::list < scene_template >& out );

	int32_t templating_find ( const stock::list < scene_template >& all, const char* name );

	bool templating_text ( const scene_template& one, stock::text& out, stock::text& why );

	stock::text templating_scene_path ( const stock::text& project_folder, const stock::text& wanted );

	bool templating_new ( action_context& at, const action_values& given, action_result& out );

	bool templating_save ( action_context& at, const action_values& given, action_result& out );

	bool templating_listed ( action_context& at, const action_values& given, action_result& out );

	bool templating_ask ( action_context& at, const action_values& given, action_result& out );

}