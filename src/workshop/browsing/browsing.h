#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/listing/listing.h"

namespace workshop {

	void browsing_register ( action_registry& registry );

	stock::text browsing_root ( const project& game );

	bool browsing_folder ( const action_context& at, const char* given, stock::text& folder, stock::text& why );

	bool browsing_list ( action_context& at, const action_values& given, action_result& out );

	bool browsing_show ( action_context& at, const action_values& given, action_result& out );

}