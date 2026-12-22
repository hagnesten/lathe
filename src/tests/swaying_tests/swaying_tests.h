#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/swaying/swaying.h"

#define SWAYING_TEST_STEP ( 1.0f / 60.0f )
#define SWAYING_TEST_LENGTH 0.5f

namespace tests {

	struct sway_bench {

		animation::skeleton bones;
		animation::pose rest;
		animation::sway_rule rule;
		stock::list < int32_t > chain;
		stock::list < animation::hit_capsule > around;
		stock::list < animation::sway_tip > tips;
		stock::vector3d origin;

	};

	void swaying_bench ( check& report, sway_bench& made );

	stock::vector3 swaying_run ( sway_bench& made, int32_t ticks );

	world::entity swaying_add ( animator_stage& stage, const char* joint, int32_t order );

	void sway_hangs_where_pull_and_gravity_balance ( check& report );

	void sway_lags_swings_past_and_comes_back ( check& report );

	void sway_streams_out_by_its_share_of_air ( check& report );

	void sway_hangs_the_same_where_its_body_is_drawn ( check& report );

	void sway_keeps_its_limit_and_stays_out_of_the_body ( check& report );

	void sway_moves_characters_on_the_tick_and_rewinds ( check& report );

	void swaying_tests ( suite& into );

}