#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"

namespace tests {

	void rounding_cube ( models::model& out );

	void rounding_sheet ( int32_t across, models::model& out );

	int32_t rounding_open_edges ( const models::model& made );

	void faces_come_whole_from_a_file ( check& report );

	void faces_give_back_their_outline ( check& report );

	void faces_are_written_whole ( check& report );

	void faces_written_round ( bool mirrored, const stock::text ( &paths ) [ 2 ], check& report );

	void rounding_places_points_by_the_rule ( check& report );

	void rounding_keeps_a_flat_sheet ( check& report );

	void rounding_keeps_looks_and_pictures ( check& report );

	void rounding_carries_shapes_and_skins ( check& report );

	void rounding_survives_damage ( check& report );

	void rounding_tests ( suite& into );

}