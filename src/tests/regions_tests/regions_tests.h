#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	world::entity regions_camera ( world::world& game, double across );

	world::entity regions_make ( world::world& game, const lathe::zone_3d& zone );

	void regions_reach_as_far_as_they_say ( check& report );

	void regions_mix_into_the_camera ( check& report );

	void regions_lie_over_each_other_in_order ( check& report );

	void regions_change_color_tables_halfway ( check& report );

	void regions_tests ( suite& into );

}