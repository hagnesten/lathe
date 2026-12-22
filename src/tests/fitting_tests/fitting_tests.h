#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "models/fitting/fitting.h"

namespace tests {

	void fitting_cube ( models::model& out );

	void fitting_posed ( const models::model& made, int32_t clip, float time, stock::list < stock::vector3 >& out );

	void fitting_moves_what_is_posed_the_same_way ( check& report );

	void fitting_makes_flat_and_smooth_normals ( check& report );

	void fitting_keeps_morphs_with_their_corners ( check& report );

	void fitting_puts_the_origin_and_turns_faces ( check& report );

	void fitting_reads_the_settings_of_a_file ( check& report );

	void fitting_tests ( suite& into );

}