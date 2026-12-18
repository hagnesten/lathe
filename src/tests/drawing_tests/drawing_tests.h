#pragma once

#include "tests/suite/suite.h"
#include "play/drawing/drawing.h"

namespace tests {

	struct drawing_seen {

		stock::list < lathe::shape > shapes;
		int32_t scenes = 0;
		int32_t items = 0;
		float width = 0.0f;
		float view_projection [ 16 ] = { };
		float first_model [ 16 ] = { };
		float clear [ 4 ] = { };

	};

	void drawing_record ( void* given, const lathe::shape& one );

	void drawing_scene_record ( void* given, const graphics::scene_view& view, float width, float height );

	void drawing_places_meshes_for_a_camera ( check& report );

	world::entity drawing_entity ( world::world& game, double x, double y, double z );

	bool drawing_near ( float a, float b );

	void drawing_places_shapes_in_the_view ( check& report );

	void drawing_types_match_the_sdk ( check& report );

	void drawing_tests ( suite& into );

}