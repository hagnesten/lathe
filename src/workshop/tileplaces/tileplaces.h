#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void tileplaces_register ( action_registry& registry );

	bool tileplaces_place ( action_context& at, const action_values& given, action_result& out );

	void tileplaces_write ( const stock::list < uint8_t >& bytes, int64_t tile, const char* pattern, stock::list < uint8_t >& out );

}