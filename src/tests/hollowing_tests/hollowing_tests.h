#pragma once

#include "tests/suite/suite.h"
#include "tests/shell_tests/shell_tests.h"
#include "gui/nodes/nodes.h"
#include "play/carving/carving.h"
#include "stock/math/positions/positions.h"

namespace tests {

	uint64_t hollowing_volume ( shell_bench& bench, const char* rest, gui::node& view );

	void hollowing_drag ( shell_bench& bench, const gui::node& view, stock::vector3d from, stock::vector3d to, int32_t steps );

	int32_t hollowing_kind_count ( const world::world& game, world::entity one, uint32_t kind );

	void hollowing_brush_cuts_along_a_drag ( check& report );

	void hollowing_brush_fills_and_paints ( check& report );

	void hollowing_brush_builds_in_an_empty_volume ( check& report );

	void hollowing_brush_follows_a_turned_volume ( check& report );

	void hollowing_brush_is_put_down ( check& report );

	void hollowing_clicks_meet_the_cells ( check& report );

	void hollowing_kinds_go_by_name ( check& report );

	void hollowing_paints_by_action ( check& report );

	void hollowing_tests ( suite& into );

}