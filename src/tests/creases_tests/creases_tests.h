#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/containers/list/list.h"
#include "stock/math/matrices/matrices.h"
#include "stock/strings/writer/writer.h"

namespace tests {

	bool creases_begin ( check& report, materials_case& one );

	graphics::mesh_item creases_box ( float left, float right, float tall );

	void creases_say ( check& report, bool passed, stock::writer& words );

	float creases_light ( const stock::list < uint8_t >& pixels, int32_t x );

	float creases_left ( const stock::list < uint8_t > ( &pixels ) [ 2 ], int32_t x, int32_t y );

	void creases_read_the_camera ( check& report );

	void creases_leave_open_ground_alone ( check& report );

	void creases_leave_no_specks_at_edges ( check& report );

	void creases_darken_as_a_wall_hides_the_sky ( check& report );

	void creases_contacts_shade_what_is_near ( check& report );

	void creases_throw_light_begin ( check& report, materials_case& one );

	void creases_throw_light_on_what_is_near ( check& report );

	void creases_throw_light_evenly ( check& report );

	void creases_throw_light_the_same_on_the_graphics_card ( check& report );

	void creases_come_from_the_components ( check& report );

	void creases_match_on_the_graphics_card ( check& report );

	void creases_tests ( suite& into );

}