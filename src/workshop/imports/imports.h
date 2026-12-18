#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define IMPORTS_SPLIT '|'

namespace workshop {

	void imports_register ( action_registry& registry );

	bool imports_files ( action_context& at, const action_values& given, action_result& out );

	bool imports_scan ( action_context& at, const action_values& given, action_result& out );

	bool imports_ask ( action_context& at, const action_values& given, action_result& out );

	void imports_split ( const char* given, stock::list < stock::text >& out );

	stock::text imports_line ( const stock::list < stock::text >& files, const stock::text& folder );

}