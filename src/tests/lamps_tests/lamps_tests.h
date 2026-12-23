#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "graphics/canvas/canvas.h"

#define LAMPS_TEST_SIZE 256
#define LAMPS_TEST_ACROSS 32
#define LAMPS_TEST_HEIGHT 8.0f
#define LAMPS_TEST_WAYS 8

namespace tests {

	float lamps_chance ( uint32_t& seed );

	void lamps_scatter ( int32_t count, uint32_t seed, stock::list < graphics::mesh_lamp >& out );

	int32_t lamps_cell ( const graphics::lamp_grid& grid, const float* view_projection, const float* place );

	bool lamps_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool lamps_draw ( check& report, gpu::device on, stock::list < uint8_t >& pixels );

	void lamps_cells_hold_every_lamp_that_reaches_them ( check& report );

	void lamps_lists_stay_within_their_room ( check& report );

	void lamps_come_nearest_first ( check& report );

	void lamps_by_the_thousand_light_the_ground ( check& report );

	void lamps_light_only_their_layers ( check& report );

	void lamps_shade_only_by_their_casters ( check& report );

	void lamps_take_layers_from_components ( check& report );

	void lamps_match_on_the_graphics_card ( check& report );

	void lamps_tests ( suite& into );

}