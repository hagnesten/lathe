#pragma once

#include "tests/suite/suite.h"
#include "world/links/transforms/transforms.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

#define FOLLOWING_NEAR 0.0001

namespace tests {

	struct following_bench {

		world::world game;
		world::schedule plan;

	};

	void following_bench_start ( following_bench& bench );

	world::entity following_make ( following_bench& bench, double x, double y, double z );

	bool following_at ( const following_bench& bench, world::entity one, double x, double y, double z );

	void following_keeps_its_place_beside_a_target ( check& report );

	void following_faces_a_target ( check& report );

	void following_goes_between_targets_and_rest ( check& report );

	void following_settles_chains_in_order ( check& report );

	void following_works_in_2d ( check& report );

	void following_starts_from_here_in_the_editor ( check& report );

	void following_edits_one_target_at_a_time ( check& report );

	void following_tests ( suite& into );

}