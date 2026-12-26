#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "content/importing/importing.h"

#define IMPORTS_SPLIT '|'

namespace workshop {

	void imports_register ( action_registry& registry );

	bool imports_files ( action_context& at, const action_values& given, action_result& out );

	bool imports_again ( action_context& at, const action_values& given, action_result& out );

	bool imports_scan ( action_context& at, const action_values& given, action_result& out );

	bool imports_ask ( action_context& at, const action_values& given, action_result& out );

	void imports_split ( const char* given, stock::list < stock::text >& out );

	bool imports_folder ( const action_context& at, const char* named, stock::text& folder, stock::text& why );

	int32_t imports_follow ( const content::asset_database& base, world::world& in );

	bool imports_report ( const stock::list < content::import_result >& done, const stock::text& folder, const stock::text& root, action_result& out );

}