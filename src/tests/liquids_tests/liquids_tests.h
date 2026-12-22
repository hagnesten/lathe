#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "play/sloshing/sloshing.h"

namespace tests {

	graphics::mesh_item liquids_box ( const char* material, float fill, float lean );

	const uint8_t* liquids_pixel ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	int32_t liquids_level ( const stock::list < uint8_t >& pixels, int32_t x );

	void liquids_run ( const lathe::liquid_3d& of, world::placed_transform& placed, float push, float step, int32_t ticks, play::slosh_state& state );

	uint32_t liquids_edits ( const world::world& in );

	void liquids_lean_against_a_push ( check& report );

	void liquids_swing_the_same_at_every_rate ( check& report );

	void liquids_reach_their_level ( check& report );

	void liquids_show_one_layer_when_seen_through ( check& report );

	void liquids_cast_a_shadow_up_to_their_level ( check& report );

	void liquids_are_drawn_from_the_world ( check& report );

	void liquids_match_on_the_graphics_card ( check& report );

	void liquids_tests ( suite& into );

}