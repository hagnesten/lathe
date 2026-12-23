#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"

#define RAGDOLL_TEST_HASH 0xFC451146B4187A3Dull

namespace tests {

	void ragdoll_ground ( animator_stage& stage );

	uint64_t ragdoll_hash ( animator_stage& stage );

	void hit_boxes_follow_the_pose ( check& report );

	void ragdoll_descriptions_write_and_read ( check& report );

	void ragdoll_files_are_read_once_until_they_change ( check& report );

	void ragdolls_fall_and_rest_on_the_ground ( check& report );

	void ragdolls_give_the_same_bits_after_600_ticks ( check& report );

	void ragdolls_blend_back_to_animation ( check& report );

	void hit_reactions_push_bones_and_settle ( check& report );

	void ragdoll_tests ( suite& into );

}