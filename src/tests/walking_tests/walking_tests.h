#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "physics/dynamics/space/space.h"
#include "physics/moving/walking/walking.h"

#define WALKING_RATES 5

namespace tests {

	struct walked {

		physics::walk_state state;
		stock::list < physics::walk_event > events;

	};

	int32_t walking_box ( physics::space& into, stock::vector3 at, stock::vector3 half, stock::quaternion turned = { } );

	void walking_go ( physics::space& in, const physics::walk_settings& how, const stock::list < physics::walk_order >& keys, double seconds, int32_t rate, walked& out );

	int32_t walking_count ( const walked& of, physics::walk_happening kind );

	const physics::walk_event* walking_event ( const walked& of, physics::walk_happening kind, int32_t which );

	void walking_reaches_speed_and_stops_where_the_sums_say ( check& report );

	void walking_jumps_as_high_and_far_as_the_sums_say ( check& report );

	void walking_is_the_same_at_every_tick_rate ( check& report );

	void walking_rounds_corners_alike_at_every_tick_rate ( check& report );

	void walking_climbs_steps_and_slopes_and_stops_at_walls ( check& report );

	void walking_leaves_edges_and_forgives_late_and_early_jumps ( check& report );

	void walking_crouches_under_and_stands_when_it_fits ( check& report );

	void walking_rides_what_it_stands_on ( check& report );

	int32_t walking_pool ( physics::space& into, stock::vector3 at, stock::vector3 half );

	void walking_swims_as_the_sums_say ( check& report );

	void walking_swims_alike_at_every_tick_rate ( check& report );

	void walking_starts_on_the_ground_it_touches ( check& report );

	void walking_tests ( suite& into );

}