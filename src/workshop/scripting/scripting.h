#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define SCRIPTING_EXTENSION ".steps"
#define SCRIPTING_DEEPEST 8

namespace workshop {

	struct script_line {

		int32_t number = 0;
		stock::text keeps;
		stock::text action;
		action_values given;

	};

	struct script_names {

		stock::list < stock::text > names;
		stock::list < stock::text > values;

	};

	void scripting_register ( action_registry& registry );

	bool scripting_read ( const char* letters, int32_t size, stock::list < script_line >& out, stock::text& why );

	bool scripting_split ( const stock::text& line, stock::text& keeps, stock::text& command );

	bool scripting_known ( const action_registry& registry, const stock::list < script_line >& lines, stock::text& why );

	bool scripting_fill ( const script_names& known, const stock::text& value, stock::text& out, stock::text& why );

	void scripting_keep ( script_names& known, const stock::text& name, const stock::text& value );

	stock::text scripting_said ( int32_t line, const stock::text& action, const stock::text& message );

	stock::text scripting_path ( const action_context& at, const char* path );

	bool scripting_lines ( action_context& at, const stock::list < script_line >& lines, const char* title, action_result& out );

	bool scripting_run ( action_context& at, const action_values& given, action_result& out );

	bool scripting_pick ( action_context& at, const action_values& given, action_result& out );

}