#pragma once

#include "tests/suite/suite.h"
#include "play/drawing/drawing.h"

namespace tests {

	struct drawing_seen {

		stock::list < lathe::shape > shapes;

	};

	void drawing_record ( void* given, const lathe::shape& one );

	world::entity drawing_entity ( world::world& game, double x, double y, double z );

	bool drawing_near ( float a, float b );

	void drawing_places_shapes_in_the_view ( check& report );

	void drawing_types_match_the_sdk ( check& report );

	void drawing_tests ( suite& into );

}