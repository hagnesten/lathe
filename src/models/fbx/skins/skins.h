#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/binding/binding.h"
#include "models/model/model.h"
#include "models/fbx/objects/objects.h"

namespace models {

	bool fbx_skin_twists ( const fbx_file& file, int32_t skin_object );

	int32_t fbx_skin_of ( const fbx_file& file, int32_t geometry );

	bool fbx_skin_read ( fbx_file& file, int32_t skin_object, int32_t points, int32_t mesh_node, const stock::matrix4& shape, model& out, binding& made, stock::text& why );

}