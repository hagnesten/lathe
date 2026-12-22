#pragma once

#include "tests/suite/suite.h"
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/quaternions/quaternions.h"
#include "models/model/model.h"

#define FBX_WRITING_TURNS 400

namespace tests {

	bool fbx_writing_round ( const models::model& from, models::model& out, stock::list < uint8_t >& file, stock::text& why );

	void fbx_writing_model ( int32_t which, models::model& out, check& report );

	stock::quaternion fbx_writing_turned ( const double* degrees );

	void fbx_writing_keeps_bent_and_moving_models ( check& report );

	void fbx_writing_keeps_shapes_and_mirrors ( check& report );

	void fbx_writing_keeps_materials_and_pictures ( check& report );

	void fbx_writing_keeps_cameras_and_lights ( check& report );

	void fbx_writing_turns_never_jump ( check& report );

	void fbx_writing_welds_points_and_counts_objects ( check& report );

	void fbx_writing_refuses_and_exports ( check& report );

	void fbx_writing_tests ( suite& into );

}