#pragma once

#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/swatches/swatches.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

namespace workshop {

	void swatches_register ( action_registry& registry );

	bool swatches_find ( const project& game, const stock::text& path, stock::list < models::swatch_set >& out, stock::text& why );

	bool swatches_write ( const project& game, const models::swatch_set& from, const stock::text& to, stock::text& made, stock::text& why );

	bool swatches_gather ( action_context& at, const action_values& given, action_result& out );

}