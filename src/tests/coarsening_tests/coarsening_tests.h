#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "models/model/model.h"
#include "stock/math/vectors/vectors.h"

namespace tests {

	void coarsening_ball ( models::model& made, int32_t across, int32_t down, float radius );

	void coarsening_sheet ( models::model& made, int32_t side, float left, float wide );

	void coarsening_finish ( models::model& made );

	float coarsening_far ( const models::model& made, const models::model_part& part, int32_t level, stock::vector3 at );

	bool coarsening_whole ( const models::model& made, const models::model_level& level );

	bool coarsening_write ( const materials_case& one, const char* name );

	void coarsening_keeps_a_ball_round ( check& report );

	void coarsening_flattens_what_is_flat ( check& report );

	void coarsening_keeps_the_picture_in_place ( check& report );

	void coarsening_leaves_no_gap_between_parts ( check& report );

	void coarsening_keeps_what_bones_and_morphs_need ( check& report );

	void coarsening_picks_a_level_by_its_error ( check& report );

	int32_t coarsening_strays ( const stock::list < uint8_t >& whole, const stock::list < uint8_t >& pixels );

	void coarsening_draws_far_models_with_less ( check& report );

	void coarsening_fades_between_levels ( check& report );

	void coarsening_draws_repeats_at_once ( check& report );

	void coarsening_comes_from_the_component ( check& report );

	void coarsening_matches_on_the_graphics_card ( check& report );

	void coarsening_tests ( suite& into );

}