#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"
#include "tests/suite/suite.h"

#define TINTS_SIDE 16

namespace tests {

	struct tints_file {

		const void* bytes = nullptr;
		int32_t size = 0;
		int32_t component = 0;
		int32_t count = 4;
		const char* type = "VEC4";

	};

	void tints_glb ( const tints_file& of, stock::list < uint8_t >& file );

	bool tints_read ( const tints_file& of, models::model& out, stock::text& why );

	bool tints_are ( const models::model_vertex& one, uint16_t r, uint16_t g, uint16_t b, uint16_t a );

	void tints_sheet ( bool striped, models::model& out );

	float tints_covered ( const models::model& made );

	void tints_come_from_gltf ( check& report );

	void tints_refuse_what_does_not_match ( check& report );

	void tints_go_back_into_gltf ( check& report );

	void tints_come_from_obj_and_collada ( check& report );

	void tints_come_from_usd ( check& report );

	void tints_go_through_fbx ( check& report );

	void tints_are_stored_and_older_files_still_open ( check& report );

	void tints_stay_when_a_mesh_is_rounded_or_thinned ( check& report );

	void tints_count_in_the_detail_levels ( check& report );

	void tints_tests ( suite& into );

}