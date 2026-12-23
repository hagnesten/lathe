#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "sim/grains/falling/falling.h"

namespace tests {

	void grain_fields_bench_start ( bodies_bench& bench );

	world::entity grain_fields_field ( world::world& game, uint32_t width, uint32_t height, float pixels );

	void grain_fields_pour ( world::world& game, world::entity into, float x, float y, float radius, const char* kind );

	void grain_fields_run ( bodies_bench& bench, world::entity field, int32_t ticks );

	int32_t grain_fields_count ( const world::world& game, world::entity one, int32_t kind );

	void grain_fields_types_match_the_sdk ( check& report );

	void grain_fields_events_pour_where_they_say ( check& report );

	void grain_fields_rewinds_to_the_same_cells ( check& report );

	void grain_fields_steps_at_its_own_rate ( check& report );

	void grain_fields_draws_a_pixel_a_cell ( check& report );

	void grain_fields_actions_paint_and_fill_as_one_step_each ( check& report );

	void grain_fields_brush_strokes_paint_the_scene_view ( check& report );

	void grain_fields_tests ( suite& into );

}