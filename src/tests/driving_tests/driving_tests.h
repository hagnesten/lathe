#pragma once

#include "tests/suite/suite.h"
#include "physics/vehicles/driving/driving.h"

#define DRIVING_TEST_STEP ( 1.0f / 60.0f )

namespace tests {

	struct driving_bench {

		physics::space space;
		physics::vehicle car;
		float step = DRIVING_TEST_STEP;

	};

	void driving_start ( driving_bench& bench, stock::quaternion lean = { } );

	void driving_run_for ( driving_bench& bench, float seconds );

	const physics::body& driving_body ( const driving_bench& bench );

	void driving_course ( float step, stock::vector3& place, float& speed );

	void driving_cars_rest_where_they_are_placed ( check& report );

	void driving_locked_wheels_stop_as_the_sums_say ( check& report );

	void driving_slow_cars_turn_on_their_circle ( check& report );

	void driving_parked_cars_hold_on_slopes ( check& report );

	void driving_courses_end_alike_at_every_tick_rate ( check& report );

	void driving_engines_shift_through_their_gears ( check& report );

	void driving_splits_share_the_torque ( check& report );

	void driving_tracks_turn_on_the_spot ( check& report );

	void driving_hovers_float_and_glide ( check& report );

	void driving_cars_push_the_ground_they_stand_on ( check& report );

	void driving_bikes_lean_into_curves ( check& report );

	void driving_tests ( suite& into );

}