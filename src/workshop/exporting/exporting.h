#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define EXPORTING_NAMES_MOST 1000

namespace workshop {

	void exporting_register ( action_registry& registry );

	bool exporting_model ( action_context& at, const action_values& given, action_result& out );

	stock::text exporting_free ( const stock::text& root, const stock::text& from, const stock::text& kind );

}