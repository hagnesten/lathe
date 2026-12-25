#pragma once

#include "graphics/baked/baking/baking.h"
#include "graphics/solids/solids.h"
#include "models/model/model.h"
#include "stock/containers/list/list.h"

namespace graphics {

	bool fitting_file ( const baked_shape& from, models::model& made );

	bool fitting_solid ( const baked_shape& from, const solid_set& solids, models::model& made );

	void fitting_pieces ( models::model& made );

	int32_t fitting_root ( stock::list < int32_t >& over, int32_t at );

}