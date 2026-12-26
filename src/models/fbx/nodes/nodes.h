#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "models/model/model.h"
#include "models/fbx/objects/objects.h"

#define FBX_NODES_MOST 262144

namespace models {

	bool fbx_nodes ( fbx_file& file, model& out, stock::text& why );

	bool fbx_worlds ( fbx_file& file, model& out, stock::text& why );

	void fbx_placing_read ( const fbx_file& file, int32_t object, fbx_placing& out );

	stock::matrix4 fbx_axis_turn ( int32_t axis, double degrees );

	stock::matrix4 fbx_euler ( const double* degrees, int32_t order );

	stock::matrix4 fbx_offset ( const double* by, double sign );

	stock::matrix4 fbx_local ( const fbx_placing& placing, const double* move, const double* turn, const double* size );

	stock::matrix4 fbx_inherited ( const fbx_placing& placing, const stock::matrix4& local, const double* above );

	int32_t fbx_above ( const fbx_file& file, int32_t object );

	stock::matrix4 fbx_shape ( const fbx_placing& placing );

	stock::matrix4 fbx_matrix_read ( const fbx_document& from, const fbx_value* array );

	stock::matrix4 fbx_to_lathe ( const fbx_file& file, const stock::matrix4& local );

}