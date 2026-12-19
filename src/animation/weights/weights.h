#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "animation/skins/skins.h"

#define WEIGHTS_FALLOFF 4.0f
#define WEIGHTS_NEAR 1.0e-4f

namespace animation {

	void weights_pack ( const float* raw, skin_vertex& out );

	void weights_unpack ( const skin_vertex& one, float* raw );

	bool weights_auto ( world::world& in, world::entity one, uint32_t columns, uint32_t rows, float falloff, stock::list < skin_vertex >& out, stock::text& why );

	void weights_rest_points ( const world::world& in, world::entity one, uint32_t columns, uint32_t rows, stock::list < double >& out );

	bool weights_stroke ( stock::list < skin_vertex >& vertices, const stock::list < double >& points, uint32_t columns, int32_t slot, double x, double y, double radius, float amount, bool smooth );

	void weights_lean ( skin_vertex& one, int32_t slot, float amount );

	void weights_smooth ( stock::list < skin_vertex >& vertices, uint32_t columns, uint32_t rows, int32_t index, float amount );

	float weights_of ( const skin_vertex& one, int32_t slot );

}