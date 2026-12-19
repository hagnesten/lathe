#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "world/world/world.h"

#define REACHING_TESTS_TICKS 90
#define REACHING_TESTS_HASH 0xc8fb42acc6b302baull

namespace tests {

	world::entity reaching_target ( world::world& game, double x, double y );

	void reaching_aim ( world::world& game, world::entity bone, world::entity target, uint32_t kind, uint32_t chain, float weight, bool flip );

	void reaching_two_bone_lands_on_reachable_targets ( check& report );

	void reaching_ccd_turns_a_chain_to_its_target ( check& report );

	void reaching_solves_in_order_on_the_tick ( check& report );

	void reaching_action_makes_a_target_and_the_editor_follows_it ( check& report );

	void reaching_tests ( suite& into );

}