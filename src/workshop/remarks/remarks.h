#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/sidecars/sidecars.h"
#include "workshop/actions/actions.h"

namespace workshop {

	void remarks_register ( action_registry& registry );

	bool remarks_places ( const action_context& at, const action_values& given, stock::list < stock::text >& out, stock::text& why );

	bool remarks_split ( const stock::text& typed, content::asset_setting& out );

	bool remarks_note ( action_context& at, const action_values& given, action_result& out );

	bool remarks_list ( action_context& at, const action_values& given, action_result& out );

}