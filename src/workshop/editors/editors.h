#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define EDITORS_FINDER "Microsoft Visual Studio/Installer/vswhere.exe"
#define EDITORS_WAIT 10000000000ll

namespace workshop {

	void editors_register ( action_registry& registry );

	bool editors_open ( action_context& at, const action_values& given, action_result& out );

	bool editors_edit ( action_context& at, const action_values& given, action_result& out );

	bool editors_save ( action_context& at, const action_values& given, action_result& out );

	bool editors_references ( action_context& at, const action_values& given, action_result& out );

	void editors_arguments ( const stock::text& solution, const char* file, int64_t line, stock::text& out );

	bool editors_find_studio ( stock::text& devenv );

}