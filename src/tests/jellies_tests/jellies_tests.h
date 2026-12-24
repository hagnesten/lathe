#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "tests/draping_tests/draping_tests.h"
#include "sdk/lathe/lathe.h"

#define JELLIES_SCENE_HASH 0xC2DDCCFCACFA10A6ull

namespace tests {

	world::entity jellies_add ( world::world& game, stock::vector3d at, const lathe::soft_body_3d& how );

	void jellies_fill_what_they_are_given ( check& report );

	void jellies_sink_under_their_own_weight ( check& report );

	void jellies_keep_their_volume_when_squeezed ( check& report );

	void jellies_take_their_entity_along ( check& report );

	void jellies_float_as_deep_as_they_weigh ( check& report );

	void jellies_push_and_carry_bodies ( check& report );

	void jellies_go_where_they_are_put_and_pinned ( check& report );

	void jellies_gain_no_energy_from_being_crushed ( check& report );

	void jellies_give_the_same_bits_however_they_run ( check& report );

	void jellies_are_drawn_with_sharp_edges ( check& report );

	void jellies_are_made_by_an_action ( check& report );

	void jellies_tests ( suite& into );

}