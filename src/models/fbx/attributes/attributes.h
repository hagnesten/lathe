#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"
#include "models/fbx/objects/objects.h"

#define FBX_STRENGTH_FULL 100.0
#define FBX_FILM_WIDTH 0.816
#define FBX_FILM_HEIGHT 0.612
#define FBX_INCH 25.4
#define FBX_GATE_HORIZONTAL 2
#define FBX_AIM_SAME 0.9999f
#define FBX_SHIFT_MOST 10.0f

namespace models {

	void fbx_attributes ( const fbx_file& file, model& out );

	void fbx_light ( const fbx_file& file, int32_t object, bool watts, model_lamp& made );

	void fbx_aim ( const fbx_file& file, const model& out, int32_t node, stock::vector3& ahead, stock::vector3& up );

	void fbx_camera ( const fbx_file& file, int32_t object, model_camera& made );

	bool fbx_in_watts ( const fbx_file& file );

	stock::vector3 fbx_axis ( const fbx_file& file, stock::vector3 axis );

}