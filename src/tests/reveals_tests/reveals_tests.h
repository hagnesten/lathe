#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	bool reveals_begin ( check& report, materials_case& one );

	bool reveals_near_step ( const stock::list < uint8_t >& pixels, int32_t step );

	void reveals_show_what_a_material_says ( check& report );

	void reveals_show_light_alone ( check& report );

	void reveals_count_rings_lamps_and_levels ( check& report );

	void reveals_draw_the_edges_of_triangles ( check& report );

	void reveals_count_what_is_drawn_over ( check& report );

	void reveals_are_picked_in_the_scene_view ( check& report );

	void reveals_match_on_the_graphics_card ( check& report );

	void reveals_tests ( suite& into );

}