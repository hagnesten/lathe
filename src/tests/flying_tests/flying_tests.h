#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "physics/dynamics/space/space.h"
#include "physics/moving/flying/flying.h"

namespace tests {

	void flying_go ( const physics::space& in, const physics::fly_settings& how, double release, double seconds, int32_t rate, physics::fly_state& state, stock::list < physics::fly_event >& events );

	void flying_lands_where_the_sums_say_from_any_moment ( check& report );

	void flying_keeps_what_a_rolling_ball_keeps ( check& report );

	void flying_bounces_and_rests_the_same_at_every_tick_rate ( check& report );

	void flying_tests ( suite& into );

}