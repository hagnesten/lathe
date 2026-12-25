#pragma once

#include "tests/suite/suite.h"
#include "tests/alembic_tests/alembic_tests.h"
#include "models/model/model.h"
#include "models/strands/strands.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"

#define STRANDS_ROUNDS 3000

namespace tests {

	stock::vector3 strands_middle ( const models::strand_plan& plan, const stock::list < float >& skin, int32_t sample );

	bool strands_whole ( const models::strand_set& set, const stock::list < float >& points, float width, stock::list < float >& skin, models::strand_plan& plan );

	bool strands_shut ( const models::model& shape );

	void strands_file ( abc_out& to, int32_t frames, bool loose, bool growing );

	void strands_follow_their_formulas ( check& report );

	void strands_close_without_a_twist ( check& report );

	void strands_take_widths_every_way ( check& report );

	void strands_come_from_usd ( check& report );

	void strands_come_from_alembic_and_move ( check& report );

	void strands_stand_still_when_points_come_and_go ( check& report );

	void strands_survive_damage ( check& report );

	void strands_tests ( suite& into );

}