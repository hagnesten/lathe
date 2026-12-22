#pragma once

#include "tests/suite/suite.h"
#include "tests/triangles_tests/triangles_tests.h"
#include "physics/geometry/splits/splits.h"

namespace tests {

	void splits_blocks ( mesh_soup& into, const char* cells, int32_t wide, int32_t high, int32_t deep );

	void splits_ring ( mesh_soup& into, float around, float thick, int32_t turns, int32_t sides );

	bool splits_of ( const mesh_soup& from, const physics::split_settings& how, stock::list < physics::hull >& out );

	float splits_volume ( const stock::list < physics::hull >& pieces );

	bool splits_inside ( const stock::list < physics::hull >& pieces, stock::vector3 point, float grown );

	void splits_leave_what_is_convex_whole ( check& report );

	void splits_cut_corners_where_they_turn_in ( check& report );

	void splits_keep_hollows_open ( check& report );

	void splits_choose_alike_on_dense_models ( check& report );

	void splits_stop_at_the_number_asked_for ( check& report );

	void splits_refuse_what_has_no_volume ( check& report );

	void splits_tests ( suite& into );

}