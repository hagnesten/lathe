#pragma once

#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "stock/strings/text/text.h"

#define COLLADA_ROUNDS 1500

namespace tests {

	stock::text collada_bench ( const char* up, const char* meter );

	stock::text collada_arm ( const char* interpolation );

	bool collada_open ( const stock::text& file, const stock::text& folder, models::model& out, stock::text& why );

	bool collada_opens ( check& report, const stock::text& file, models::model& out );

	bool collada_near ( const models::model_vertex& vertex, float x, float y, float z );

	int32_t collada_corner ( const models::model& made, float x, float y, float z );

	void collada_reads_nodes_materials_and_maps ( check& report );

	void collada_turns_axes_and_units ( check& report );

	void collada_reads_every_kind_of_faces ( check& report );

	void collada_bends_a_skin_with_its_motion ( check& report );

	void collada_names_a_lone_motion ( check& report );

	void collada_moves_blend_shapes ( check& report );

	void collada_brings_cameras_and_lights ( check& report );

	void collada_refuses_broken_files ( check& report );

	void collada_survives_damage ( check& report );

	void collada_tests ( suite& into );

}