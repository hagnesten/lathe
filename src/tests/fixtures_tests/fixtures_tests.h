#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"
#include "tests/suite/suite.h"
#include "tests/fbx_tools/fbx_tools.h"

namespace tests {

	bool fixtures_read ( const char* extra, models::model& out, stock::text& why );

	bool fixtures_near ( stock::vector3 a, float x, float y, float z );

	stock::vector3 fixtures_ahead ( const models::model& made, int32_t node, stock::vector3 ahead, stock::vector3 up );

	void fixtures_tree ( fbx_out& tree, bool blender );

	void fixtures_come_from_gltf ( check& report );

	void fixtures_come_from_fbx ( check& report );

	void fixtures_take_any_number ( check& report );

	void fixtures_scale_with_the_model ( check& report );

	void fixtures_are_made_under_the_model ( check& report );

	void fixtures_tests ( suite& into );

}