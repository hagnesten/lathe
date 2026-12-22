#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/model/model.h"
#include "models/fbx/geometry/geometry.h"
#include "models/fbx/curves/curves.h"
#include "models/fbx/layers/layers.h"
#include "models/fbx/objects/objects.h"

#define FBX_WEIGHT_FULL 100.0
#define FBX_WEIGHT_CURVE "d|DeformPercent"

namespace models {

	struct fbx_morph_track {

		int32_t channel = -1;
		int32_t layer = 0;
		fbx_curve curve;

	};

	bool fbx_morphs ( fbx_file& file, int32_t geometry, int32_t node, const fbx_mesh_run& run, const stock::matrix4& placed, bool bound, model& out, stock::text& why );

	bool fbx_morph_channel_read ( fbx_file& file, int32_t channel, int32_t node, const fbx_mesh_run& run, const stock::matrix4& placed, bool bound, model& out, stock::text& why );

	bool fbx_morph_shape ( const fbx_file& file, int32_t shape, const fbx_mesh_run& run, const stock::matrix4& placed, model_morph& made, stock::text& why );

	void fbx_morph_weights ( const fbx_morph_channel& channel, double percent, float* out );

	bool fbx_morph_track_find ( const fbx_file& file, int32_t holder, int32_t layer, stock::list < fbx_morph_track >& tracks, fbx_range& keyed, stock::text& why );

	void fbx_morph_times ( const fbx_document& from, const stock::list < fbx_morph_track >& tracks, int64_t start, int64_t stop, double frames, int32_t most, bool bent, stock::list < int64_t >& out );

	void fbx_morph_bake ( const fbx_file& file, const stock::list < fbx_motion_layer >& layers, const stock::list < fbx_morph_track >& tracks, int32_t node, int32_t targets, int64_t start, int64_t stop, model_clip& clip );

}