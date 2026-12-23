#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "tests/draping_tests/draping_tests.h"
#include "physics/soft/growing/growing.h"
#include "physics/soft/softness/softness.h"
#include "sdk/lathe/lathe.h"

#define HAIRS_SCENE_HASH 0x75C93170E485C409ull

namespace tests {

	struct hairs_strand {

		physics::soft_form form;
		physics::soft_state state;
		physics::soft_rule rule;
		physics::space space;
		stock::list < physics::zone > zones;
		stock::list < physics::soft_pin > pins;

	};

	void hairs_strand_make ( stock::vector3 out, const physics::hair_rule& how, float length, hairs_strand& made );

	void hairs_strand_run ( hairs_strand& of, float seconds );

	world::entity hairs_head ( world::world& game, stock::vector3d at, const lathe::hair_3d& how );

	void hairs_grow_evenly_over_the_top ( check& report );

	void hairs_bend_as_a_beam ( check& report );

	void hairs_lean_in_the_wind ( check& report );

	void hairs_keep_their_length_and_stay_outside ( check& report );

	void hairs_go_back_to_how_they_were_combed ( check& report );

	void hairs_ride_on_the_head ( check& report );

	void hairs_rest_on_a_collider ( check& report );

	void hairs_hang_from_the_first_tick ( check& report );

	void hairs_give_the_same_bits_however_they_run ( check& report );

	void hairs_are_added_by_an_action ( check& report );

	void hairs_are_carried_by_a_characters_head ( check& report );

	void hairs_tests ( suite& into );

}