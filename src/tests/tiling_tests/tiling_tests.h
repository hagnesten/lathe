#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "world/world/world.h"

namespace tests {

	world::entity tiling_map_make ( world::world& game, uint32_t width, uint32_t height, const char* picture );

	void tiling_types_match_the_sdk ( check& report );

	void tiling_cells_paint_and_read_back ( check& report );

	void tiling_cells_survive_a_scene_round_trip ( check& report );

	void tiling_draws_painted_cells_from_the_sheet ( check& report );

	void tiling_draws_only_cells_in_view ( check& report );

	void tiling_finds_the_cell_under_a_point ( check& report );

	uint64_t tiling_doc_map ( journal_bench& bench );

	void tiling_actions_paint_and_fill_as_one_step_each ( check& report );

	void tiling_actions_blend_with_a_rules_file ( check& report );

	void tiling_brush_tools_switch_by_action ( check& report );

	void tiling_brush_strokes_paint_the_scene_view ( check& report );

	void tiling_solid_cells_merge_into_few_boxes ( check& report );

	void tiling_solid_maps_hold_bodies_up ( check& report );

	void tiling_entity_menu_makes_2d_objects ( check& report );

	void tiling_tests ( suite& into );

}