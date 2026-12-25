#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "graphics/sheets/sheets.h"
#include "stock/containers/shared/shared.h"

#define SHEETING_TEST_FRAMES 6
#define SHEETING_TEST_WAVES 12
#define SHEETING_TEST_SETTLED 32

namespace tests {

	stock::shared < graphics::mesh_sheet > sheeting_square ( float across, int32_t steps );

	bool sheeting_begin ( check& report, materials_case& one );

	void sheeting_hang ( materials_case& one, stock::vector3 at, const stock::shared < graphics::mesh_sheet >& sheet );

	void sheeting_shows_sheets_in_mirrors ( check& report );

	void sheeting_follows_what_moves ( check& report );

	void sheeting_casts_traced_shadows ( check& report );

	void sheeting_picks_a_place_to_reuse ( check& report );

	void sheeting_matches_on_the_graphics_card ( check& report );

	void sheeting_tests ( suite& into );

}