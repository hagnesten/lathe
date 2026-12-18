#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/listing/listing.h"

#define BROWSING_TREE_MOST 512
#define BROWSING_TREE_DEEPEST 12

namespace workshop {

	struct folder_row {

		stock::text path;
		stock::text name;
		int32_t depth = 0;
		bool inner = false;

	};

	void browsing_register ( action_registry& registry );

	void browsing_tree ( const stock::text& root, const stock::list < stock::text >& closed, stock::list < folder_row >& out );

	void browsing_tree_walk ( const stock::text& folder, int32_t depth, const stock::list < stock::text >& closed, stock::list < folder_row >& out );

	stock::text browsing_root ( const project& game );

	bool browsing_folder ( const action_context& at, const char* given, stock::text& folder, stock::text& why );

	bool browsing_list ( action_context& at, const action_values& given, action_result& out );

	bool browsing_show ( action_context& at, const action_values& given, action_result& out );

}