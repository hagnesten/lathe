#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "navigation/meshes/mesh/mesh.h"

namespace navigation {

	void reaches_fill ( const mesh_view& in, int32_t start, const float* costs, stock::list < uint8_t >& out );

}