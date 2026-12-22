#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/matrices/matrices.h"
#include "models/model/model.h"

#define BINDING_KEPT 8

namespace models {

	struct bound_weights {

		int32_t joints [ BINDING_KEPT ] = { 0, 0, 0, 0, 0, 0, 0, 0 };
		float weights [ BINDING_KEPT ] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
		int32_t count = 0;

	};

	struct binding {

		int32_t skin = -1;
		stock::matrix4 bind;
		stock::list < bound_weights > points;

	};

	void binding_add ( bound_weights& one, int32_t joint, float weight );

	void binding_apply ( model& out, int32_t base, const stock::list < int32_t >& point_of, const binding& from );

}