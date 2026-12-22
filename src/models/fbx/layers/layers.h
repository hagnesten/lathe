#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/fbx/curves/curves.h"
#include "models/fbx/objects/objects.h"

#define FBX_LAYERS_MOST 256
#define FBX_LAYER_FULL 100.0
#define FBX_LAYER_POLE 0.000001

namespace models {

	struct fbx_motion_layer {

		int32_t object = -1;
		bool added = false;
		bool turns_by_angle = false;
		bool sizes_by_sum = false;
		bool fading = false;
		double weight = 1.0;
		fbx_curve fade;

	};

	bool fbx_layers ( const fbx_file& file, int32_t stack, stock::list < fbx_motion_layer >& out, stock::text& why );

	bool fbx_layer_fade ( const fbx_file& file, fbx_motion_layer& layer, stock::text& why );

	double fbx_layer_weight ( const fbx_document& from, const fbx_motion_layer& layer, int64_t time );

	double fbx_layer_mix ( const fbx_motion_layer& layer, double weight, double under, double over );

	double fbx_layer_mix_size ( const fbx_motion_layer& layer, double weight, double under, double over );

	void fbx_layer_mix_turn ( const fbx_motion_layer& layer, double weight, int32_t order, const double* over, double* turn );

	void fbx_degrees ( const stock::matrix4& turn, int32_t order, double* out );

}