#pragma once
#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "models/usd/writing/writing.h"

namespace tests {

	bool usd_writing_back ( check& report, const models::model& from, models::usd_file kind, models::model& out );

	int32_t usd_writing_node ( const models::model& made, const char* name );

	float usd_writing_gap ( const models::model& a, const models::model& b, float time );

	void usd_writes_parts_and_nodes ( check& report );

	void usd_writes_skins_shapes_and_motion ( check& report );

	void usd_writes_shapes_without_a_skin ( check& report );

	void usd_writes_joints_without_a_size ( check& report );

	void usd_writes_pictures ( check& report );

	void usd_writes_cameras_and_lights ( check& report );

	void usd_letters_keep_a_layer ( check& report );

	void usd_says_why_it_does_not_write ( check& report );

	void usd_writing_tests ( suite& into );

}