#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/matrices/matrices.h"
#include "models/model/model.h"

namespace models {

	struct model_box {

		int32_t node = -1;
		int32_t skin = -1;
		int32_t joint = -1;
		stock::vector3 low;
		stock::vector3 high;

	};

	void boxes_reach ( const model& from, stock::list < stock::vector3 >& least, stock::list < stock::vector3 >& most );

	void boxes_grow ( stock::list < model_box >& boxes, int32_t& slot, const model_box& by );

	void boxes_fill ( const model& from, stock::list < model_box >& out );

	void boxes_pose ( const stock::list < model_box >& boxes, const stock::list < model_node >& nodes, const stock::list < model_skin >& skins, const stock::list < stock::matrix4 >& deltas, stock::list < stock::matrix4 >& out );

}