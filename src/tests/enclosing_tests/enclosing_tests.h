#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "stock/math/quaternions/quaternions.h"
#include "sdk/lathe/lathe.h"

#define ENCLOSING_SCENE_HASH 0xE070EE29E8A1C97Bull

namespace tests {

	world::entity enclosing_make ( bodies_bench& bench, const lathe::enclosure& what, double x, double y, double z );

	world::entity enclosing_solid ( bodies_bench& bench, world::entity within, double x, double y, double z, uint32_t shape, bool moving );

	void enclosing_put ( bodies_bench& bench, world::entity one, stock::vector3d place, stock::quaternion turn );

	void enclosing_speed ( bodies_bench& bench, world::entity one, stock::vector3 velocity );

	stock::vector3 enclosing_speed_of ( const bodies_bench& bench, world::entity one );

	bool enclosing_is_in ( const bodies_bench& bench, world::entity one, world::entity within );

	void enclosing_scene ( bodies_bench& bench, stock::list < world::entity >& ships );

	void enclosing_scene_run ( bodies_bench& bench, const stock::list < world::entity >& ships, int32_t from, int32_t ticks );

	void enclosing_a_moving_ship_keeps_its_inside_to_the_bit ( check& report );

	void enclosing_a_sleeping_inside_costs_a_moving_ship_nothing ( check& report );

	void enclosing_ropes_cloth_and_liquids_move_with_their_ship ( check& report );

	void enclosing_a_ship_that_is_a_body_carries_and_lets_go ( check& report );

	void enclosing_speeding_up_is_felt_as_asked ( check& report );

	void enclosing_a_turning_station_leaves_a_free_ball_where_it_is ( check& report );

	void enclosing_a_tilted_deck_lets_its_load_slide ( check& report );

	void enclosing_crossing_keeps_the_way_through_the_world ( check& report );

	void enclosing_a_walker_boards_a_moving_deck ( check& report );

	void enclosing_probes_look_into_every_enclosure ( check& report );

	void enclosing_small_flat_worlds_share_one_place ( check& report );

	void enclosing_scene_ends_in_fixed_bits ( check& report );

	void enclosing_are_made_by_an_action ( check& report );

	void enclosing_tests ( suite& into );

}