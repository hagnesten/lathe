#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define KEYING_FILE "shortcuts.lines"
#define KEYING_ALIASES 4
#define KEYING_BROWSE "keys_"

namespace workshop {

	void keying_register ( action_registry& registry );

	bool keying_run ( action_context& at, const action_values& given, action_result& out );

	bool keying_reset_run ( action_context& at, const action_values& given, action_result& out );

	bool keying_export ( action_context& at, const action_values& given, action_result& out );

	bool keying_import ( action_context& at, const action_values& given, action_result& out );

	bool keying_reset ( action_registry& registry, const char* action, stock::text& why );

	const action_definition* keying_holder ( const action_registry& registry, const stock::text& keys );

	bool keying_chord_fine ( const char* keys );

	stock::text keying_alias ( const char* chord );

	bool keying_set ( action_registry& registry, const char* action, const char* keys, stock::text& why );

	bool keying_save ( const action_registry& registry, const stock::text& path, stock::text& why );

	int32_t keying_load ( action_registry& registry, const stock::text& path );

	bool keying_file ( stock::text& out );

}