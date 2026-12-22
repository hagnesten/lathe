#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"

namespace models {

	int32_t joining_apply ( model& made );

	void joining_moved ( const model& made, stock::list < bool >& out );

	bool joining_alike ( const model_part& a, const model_part& b );

}