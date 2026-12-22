#pragma once

#include "tests/suite/suite.h"
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"

#define GLB_TESTS_TIMES 5

namespace tests {

	bool glb_round ( const models::model& from, models::model& out, stock::list < uint8_t >& file, stock::text& why );

	void glb_corners_of ( const models::model& made, int32_t clip, float time, stock::list < stock::vector3 >& places, stock::list < stock::vector3 >& facings );

	float glb_apart ( const models::model& a, const models::model& b, int32_t clip );

	void glb_keeps_bent_and_moving_models ( check& report );

	void glb_keeps_morphs_layers_and_mirrors ( check& report );

	void glb_bends_normals_on_stretched_nodes ( check& report );

	void glb_keeps_materials_and_pictures ( check& report );

	void glb_keeps_cameras_and_lights ( check& report );

	void glb_writes_loose_parts_and_side_files ( check& report );

	void glb_exports_from_an_action ( check& report );

	void glb_tests ( suite& into );

}