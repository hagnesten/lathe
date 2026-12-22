#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	bool wind_begin ( check& report, materials_case& one );

	graphics::mesh_item wind_blade ( float across, float away );

	int32_t wind_edge ( const stock::list < uint8_t >& pixels, int32_t y, int32_t from, bool bright );

	void wind_repeats_each_turn ( check& report );

	void wind_bends_from_the_foot_up ( check& report );

	void wind_moves_every_mesh_alike ( check& report );

	void wind_moves_shadows_too ( check& report );

	void wind_draws_only_the_shadows_it_changes ( check& report );

	void wind_blows_where_its_entity_faces ( check& report );

	void wind_matches_on_the_graphics_card ( check& report );

	void wind_tests ( suite& into );

}