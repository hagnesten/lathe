#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/model/model.h"
#include "models/fbx/objects/objects.h"

#define FBX_KEPT 8

namespace models {

	struct fbx_weights {

		int32_t joints [ FBX_KEPT ] = { 0, 0, 0, 0, 0, 0, 0, 0 };
		float weights [ FBX_KEPT ] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
		int32_t count = 0;

	};

	struct fbx_skinning {

		int32_t skin = -1;
		stock::matrix4 bind;
		stock::list < fbx_weights > points;

	};

	int32_t fbx_skin_of ( const fbx_file& file, int32_t geometry );

	bool fbx_skin_read ( fbx_file& file, int32_t skin_object, int32_t points, int32_t mesh_node, const stock::matrix4& shape, model& out, fbx_skinning& made, stock::text& why );

	void fbx_weight_add ( fbx_weights& one, int32_t joint, float weight );

	void fbx_binds ( model& out, int32_t base, const stock::list < int32_t >& point_of, const fbx_skinning& skinning );

}