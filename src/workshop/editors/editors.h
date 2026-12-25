#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define EDITORS_FINDER "Microsoft Visual Studio/Installer/vswhere.exe"
#define EDITORS_WAIT 10000000000ll
#define EDITORS_AUTOMATIC 0
#define EDITORS_STUDIO 1
#define EDITORS_CODE 2
#define EDITORS_COUNT 3

namespace workshop {

	void editors_register ( action_registry& registry );

	bool editors_open ( action_context& at, const action_values& given, action_result& out );

	stock::text editors_place ( const action_context& at, const char* file );

	bool editors_edit ( action_context& at, const action_values& given, action_result& out );

	bool editors_save ( action_context& at, const action_values& given, action_result& out );

	bool editors_references ( action_context& at, const action_values& given, action_result& out );

	bool editors_analyze ( action_context& at, const action_values& given, action_result& out );

	bool editors_use ( action_context& at, const action_values& given, action_result& out );

	const char* editors_name ( int32_t editor );

	const char* editors_title ( int32_t editor );

	int32_t editors_parse ( const char* name );

	void editors_arguments ( int32_t editor, const stock::text& solution, const char* file, int64_t line, stock::text& out );

	stock::text editors_workspace ( const stock::text& solution );

	bool editors_find_studio ( stock::text& devenv );

	bool editors_find_code ( stock::text& program );

}