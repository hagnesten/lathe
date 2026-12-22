#include "tests/driving_tests/driving_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

void tests::driving_start ( driving_bench& bench, stock::quaternion lean ) {

	physics::body_definition ground;
	physics::body_definition body;

	physics::space_start ( bench.space, { } );
	ground.kind = physics::body_kind::STATIC;
	ground.rotation = lean;
	ground.position = stock::rotate ( lean, { 0.0f, -0.5f, 0.0f } );
	ground.collider.half = { 4000.0f, 0.5f, 4000.0f };
	ground.key = 1;
	physics::space_add_body ( bench.space, ground );
	body.rotation = lean;
	body.position = stock::rotate ( lean, { 0.0f, 0.6f, 0.0f } );
	body.collider.half = { 0.8f, 0.25f, 2.0f };
	body.mass = 1200.0f;
	body.angular_damping = 0.0f;
	body.key = 2;
	bench.car.body = physics::space_add_body ( bench.space, body );
	bench.car.drag = 0.0f;
	bench.car.steer_ease = 0.0f;
	bench.car.assist = 0.0f;

	for ( int32_t i = 0; i < 4; i++ ) {

		physics::vehicle_wheel wheel;

		wheel.home = { i % 2 == 0 ? -0.75f : 0.75f, -0.25f, i < 2 ? -1.2f : 1.4f };
		wheel.turn_most = i < 2 ? 0.6f : 0.0f;
		wheel.driven = i >= 2;
		wheel.brake = 6000.0f;
		wheel.hold = i >= 2 ? 6000.0f : 0.0f;
		bench.car.wheels.push ( wheel );

	}

}

void tests::driving_run_for ( driving_bench& bench, float seconds ) {

	int32_t count = stock::round_to_int32 ( seconds / bench.step );

	for ( int32_t i = 0; i < count; i++ ) {

		physics::driving_step ( bench.space, bench.car, bench.step );
		physics::space_step ( bench.space, bench.step );

	}

}

const physics::body& tests::driving_body ( const driving_bench& bench ) {

	return bench.space.bodies [ bench.car.body ];

}

void tests::driving_course ( float step, stock::vector3& place, float& speed ) {

	driving_bench bench;

	driving_start ( bench );
	bench.step = step;
	bench.car.throttle = 0.4f;
	driving_run_for ( bench, 3.0f );
	bench.car.steer = 0.2f;
	driving_run_for ( bench, 2.0f );
	bench.car.throttle = 0.0f;
	bench.car.steer = -0.2f;
	bench.car.brake = 0.05f;
	driving_run_for ( bench, 1.0f );
	place = driving_body ( bench ).place.position;
	speed = bench.car.speed;

}

void tests::driving_cars_rest_where_they_are_placed ( check& report ) {

	driving_bench bench;

	driving_start ( bench );
	driving_run_for ( bench, 3.0f );

	const physics::body& one = driving_body ( bench );
	const stock::list < physics::vehicle_wheel >& wheels = bench.car.wheels;

	report.close ( static_cast < double > ( one.place.position.y ), 0.6, 0.002, "a car stays at the height it was placed at" );
	report.close ( static_cast < double > ( one.place.position.z ), 0.0, 0.002, "and does not roll away" );
	report.close ( static_cast < double > ( wheels [ 0 ].load + wheels [ 1 ].load ), 6338.8, 20.0, "its front wheels carry 1.4 parts in 2.6 of its weight" );
	report.close ( static_cast < double > ( wheels [ 2 ].load + wheels [ 3 ].load ), 5433.2, 20.0, "and its rear wheels the rest" );

}

void tests::driving_locked_wheels_stop_as_the_sums_say ( check& report ) {

	driving_bench bench;

	driving_start ( bench );
	physics::space_set_velocity ( bench.space, bench.car.body, { 0.0f, 0.0f, -20.0f }, { } );

	for ( physics::vehicle_wheel& wheel : bench.car.wheels )
		wheel.spin = 20.0f / wheel.radius;

	bench.car.brake = 1.0f;
	driving_run_for ( bench, 4.0f );
	report.close ( static_cast < double > ( -driving_body ( bench ).place.position.z ), 23.17, 0.6, "from 20 m/s, sliding on 0.88 of its weight, a car stops in 23.17 m" );
	report.close ( static_cast < double > ( stock::length ( driving_body ( bench ).velocity ) ), 0.0, 0.001, "and stands still" );

	driving_bench helped;

	driving_start ( helped );
	physics::space_set_velocity ( helped.space, helped.car.body, { 0.0f, 0.0f, -20.0f }, { } );

	for ( physics::vehicle_wheel& wheel : helped.car.wheels )
		wheel.spin = 20.0f / wheel.radius;

	helped.car.assist = 1.0f;
	helped.car.brake = 1.0f;
	driving_run_for ( helped, 0.5f );
	report.expect ( helped.car.wheels [ 0 ].spin > 25.0f, stock::writer ( ).add ( "with assist the brakes let go before the wheels lock, " ).fixed ( helped.car.wheels [ 0 ].spin, 1 ).get ( ) );
	driving_run_for ( helped, 3.5f );
	report.close ( static_cast < double > ( -driving_body ( helped ).place.position.z ), 19.53, 1.0, "and it stops within 2 m of the 18.53 m that 1.1 of its weight allows" );

}

void tests::driving_slow_cars_turn_on_their_circle ( check& report ) {

	driving_bench bench;
	stock::vector3 least = { 1.0e6f, 0.0f, 1.0e6f };
	stock::vector3 most = { -1.0e6f, 0.0f, -1.0e6f };

	driving_start ( bench );
	bench.car.steer = 1.0f;
	bench.car.throttle = 0.05f;
	driving_run_for ( bench, 4.0f );

	for ( int32_t i = 0; i < 1800; i++ ) {

		driving_run_for ( bench, DRIVING_TEST_STEP );

		const physics::pose& at = driving_body ( bench ).place;
		stock::vector3 axle = physics::pose_point ( at, { 0.0f, 0.0f, 1.4f } );

		bench.car.throttle = bench.car.speed < 1.5f ? 0.1f : 0.0f;
		least = { stock::min ( least.x, axle.x ), 0.0f, stock::min ( least.z, axle.z ) };
		most = { stock::max ( most.x, axle.x ), 0.0f, stock::max ( most.z, axle.z ) };

	}

	report.close ( static_cast < double > ( most.x - least.x ), 7.60, 0.2, stock::writer ( ).add ( "with 0.6 radians of steering and 2.6 m between its axles, its rear axle goes round a circle 7.60 m across, at " ).fixed ( bench.car.speed, 2 ).add ( " m/s" ).get ( ) );
	report.close ( static_cast < double > ( most.z - least.z ), 7.60, 0.2, "the other way across as well" );
	report.expect ( bench.car.wheels [ 1 ].turn > bench.car.wheels [ 0 ].turn, "and the inner wheel is turned further than the outer one" );

}

void tests::driving_parked_cars_hold_on_slopes ( check& report ) {

	driving_bench bench;
	stock::quaternion lean = { stock::sin ( 0.15f ), 0.0f, 0.0f, stock::cos ( 0.15f ) };

	driving_start ( bench, lean );
	bench.car.hold = 1.0f;
	driving_run_for ( bench, 2.0f );

	stock::vector3 before = driving_body ( bench ).place.position;

	driving_run_for ( bench, 10.0f );
	report.close ( static_cast < double > ( stock::length ( driving_body ( bench ).place.position - before ) ), 0.0, 0.001, "on a slope of 17 degrees with its hold on, a car stays within a millimeter for ten seconds" );
	bench.car.hold = 0.0f;
	bench.space.bodies [ bench.car.body ].can_sleep = false;
	physics::space_wake ( bench.space, bench.car.body );
	driving_run_for ( bench, 2.0f );
	report.expect ( stock::length ( driving_body ( bench ).place.position - before ) > 3.0f, "let go it rolls away" );

}

void tests::driving_courses_end_alike_at_every_tick_rate ( check& report ) {

	const float rates [ 4 ] = { 30.0f, 64.0f, 128.0f, 1000.0f };
	stock::vector3 wanted;
	float speed = 0.0f;

	driving_course ( 1.0f / 480.0f, wanted, speed );
	report.expect ( stock::length ( wanted ) > 30.0f, stock::writer ( ).add ( "the course is over 30 m long and ends at " ).fixed ( speed, 2 ).add ( " m/s: " ).fixed ( stock::length ( wanted ), 2 ).get ( ) );

	for ( float rate : rates ) {

		stock::vector3 place;
		float ended = 0.0f;

		driving_course ( 1.0f / rate, place, ended );
		report.close ( static_cast < double > ( stock::length ( place - wanted ) ), 0.0, 0.05, stock::writer ( ).add ( "at " ).fixed ( rate, 0 ).add ( " ticks a second it ends in the same place" ).get ( ) );
		report.close ( static_cast < double > ( ended ), static_cast < double > ( speed ), 0.05, "at the same speed" );

	}

}

void tests::driving_engines_shift_through_their_gears ( check& report ) {

	driving_bench bench;
	physics::gearbox box;
	int32_t highest = 0;
	bool rising = true;

	report.close ( static_cast < double > ( physics::engines_ratio ( box, 1 ) ), 13.32, 0.001, "first gear turns the engine 13.32 times for each turn of the wheels" );
	report.close ( static_cast < double > ( physics::engines_ratio ( box, 5 ) ), 2.96, 0.001, "and fifth 2.96 times" );
	report.close ( static_cast < double > ( physics::engines_ratio ( box, -1 ) ), -12.58, 0.001, "reverse turns them back" );
	driving_start ( bench );
	bench.car.drag = 0.45f;
	bench.car.throttle = 1.0f;

	for ( int32_t i = 0; i < 1500; i++ ) {

		int32_t before = bench.car.gear;

		driving_run_for ( bench, DRIVING_TEST_STEP );
		rising = rising && bench.car.gear >= before;
		highest = stock::max ( highest, bench.car.gear );

	}

	report.expect ( rising, "it never shifts down while it speeds up" );
	report.same ( highest, 5, "at full throttle it shifts up to fifth" );
	report.expect ( bench.car.speed > 55.0f, stock::writer ( ).add ( "and passes 55 m/s, " ).fixed ( bench.car.speed, 1 ).get ( ) );
	bench.car.throttle = 0.0f;
	bench.car.brake = 0.15f;
	driving_run_for ( bench, 60.0f );
	report.expect ( bench.car.gear == 1 && stock::abs ( bench.car.speed ) < 0.01f, "braked to a stop it is back in first" );
	report.close ( static_cast < double > ( bench.car.engine_speed ), 94.0, 20.0, "with its engine idling" );
	bench.car.brake = 0.0f;
	bench.car.throttle = -0.5f;
	driving_run_for ( bench, 2.0f );
	report.expect ( bench.car.gear == -1 && bench.car.speed < -2.0f, "and then backs up" );

}

void tests::driving_splits_share_the_torque ( check& report ) {

	const physics::vehicle_split kinds [ 3 ] = { physics::vehicle_split::OPEN, physics::vehicle_split::LIMITED, physics::vehicle_split::LOCKED };
	float speeds [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		driving_bench bench;

		driving_start ( bench );
		bench.car.split = kinds [ i ];
		bench.car.wheels [ 2 ].grip.grip = 0.05f;
		bench.car.throttle = 1.0f;
		driving_run_for ( bench, 2.0f );
		speeds [ i ] = bench.car.speed;

		if ( i == 2 )
			report.close ( static_cast < double > ( bench.car.wheels [ 2 ].spin ), static_cast < double > ( bench.car.wheels [ 3 ].spin ), 0.001, "locked, both wheels turn alike" );
		else
			report.expect ( bench.car.wheels [ 2 ].spin > bench.car.wheels [ 3 ].spin * 1.5f, "with one wheel on ice, that wheel spins" );

	}

	report.expect ( speeds [ 1 ] > speeds [ 0 ] * 1.5f, stock::writer ( ).add ( "a limited split pulls away faster than an open one, " ).fixed ( speeds [ 0 ], 2 ).add ( " and " ).fixed ( speeds [ 1 ], 2 ).get ( ) );
	report.expect ( speeds [ 2 ] > speeds [ 0 ] * 1.5f, stock::writer ( ).add ( "and so does a locked one, " ).fixed ( speeds [ 2 ], 2 ).get ( ) );

}

void tests::driving_tracks_turn_on_the_spot ( check& report ) {

	driving_bench bench;

	driving_start ( bench );
	bench.car.kind = physics::vehicle_kind::TRACKS;

	for ( physics::vehicle_wheel& wheel : bench.car.wheels ) {

		wheel.turn_most = 0.0f;
		wheel.driven = true;
		wheel.grip.side_grip = 0.6f;

	}

	bench.car.steer = 1.0f;
	driving_run_for ( bench, 3.0f );
	report.expect ( driving_body ( bench ).angular_velocity.y < -0.3f, stock::writer ( ).add ( "steered right, tracks turn right, " ).fixed ( driving_body ( bench ).angular_velocity.y, 2 ).get ( ) );
	report.close ( static_cast < double > ( stock::length ( driving_body ( bench ).place.position - stock::vector3 { 0.0f, 0.6f, 0.0f } ) ), 0.0, 0.3, "on the spot" );
	report.close ( static_cast < double > ( bench.car.wheels [ 0 ].spin ), static_cast < double > ( bench.car.wheels [ 2 ].spin ), 0.001, "the wheels of one side turn as one" );
	report.close ( static_cast < double > ( bench.car.wheels [ 0 ].spin ), static_cast < double > ( -bench.car.wheels [ 1 ].spin ), 0.6, "and the other side turns back" );
	bench.car.steer = 0.0f;
	bench.car.throttle = 0.6f;
	driving_run_for ( bench, 3.0f );
	report.expect ( bench.car.speed > 3.0f && stock::abs ( driving_body ( bench ).angular_velocity.y ) < 0.01f, "let go they run straight ahead" );

}

void tests::driving_hovers_float_and_glide ( check& report ) {

	driving_bench bench;

	driving_start ( bench );
	bench.car.kind = physics::vehicle_kind::HOVER;
	bench.car.drag = 0.5f;
	driving_run_for ( bench, 3.0f );
	report.close ( static_cast < double > ( driving_body ( bench ).place.position.y ), 0.6, 0.002, "a hover floats at the height it was placed at" );
	bench.car.throttle = 1.0f;
	driving_run_for ( bench, 4.0f );
	report.close ( static_cast < double > ( bench.car.speed ), 39.4, 0.7, "pushed with 12000 N against 0.5 of its speed squared, 1200 kg are at 39.4 m/s after four seconds" );
	bench.car.throttle = 0.0f;
	bench.car.steer = 1.0f;
	driving_run_for ( bench, 2.0f );
	report.close ( static_cast < double > ( driving_body ( bench ).angular_velocity.y ), -1.2, 0.05, "and it turns right at the speed it is set to" );

}

void tests::driving_cars_push_the_ground_they_stand_on ( check& report ) {

	driving_bench bench;
	physics::body_definition deck;

	driving_start ( bench );
	deck.position = { 0.0f, 9.5f, 0.0f };
	deck.collider.half = { 3.0f, 0.5f, 40.0f };
	deck.mass = 6000.0f;
	deck.gravity_scale = 0.0f;
	deck.angular_damping = 0.0f;
	deck.key = 3;

	int32_t under = physics::space_add_body ( bench.space, deck );

	physics::space_set_pose ( bench.space, bench.car.body, { { 0.0f, 10.6f, 0.0f }, { } } );
	bench.car.throttle = 1.0f;
	driving_run_for ( bench, 1.0f );

	float whole = driving_body ( bench ).velocity.z * 1200.0f + bench.space.bodies [ under ].velocity.z * 6000.0f;

	report.expect ( bench.car.speed > 1.5f, stock::writer ( ).add ( "a car drives along a floating deck, " ).fixed ( bench.car.speed, 2 ).get ( ) );
	report.close ( static_cast < double > ( whole ), 0.0, 60.0, "and pushes the deck back as hard as itself on" );

}

void tests::driving_bikes_lean_into_curves ( check& report ) {

	driving_bench bench;

	driving_start ( bench );
	bench.car.balance = 1.0f;
	bench.car.wheels.cut ( 2 );

	for ( int32_t i = 0; i < 2; i++ ) {

		bench.car.wheels [ i ].home = { 0.0f, -0.25f, i == 0 ? -1.3f : 1.3f };
		bench.car.wheels [ i ].turn_most = i == 0 ? 0.5f : 0.0f;
		bench.car.wheels [ i ].driven = i == 1;
		bench.car.wheels [ i ].width = 0.12f;

	}

	bench.car.throttle = 0.4f;
	driving_run_for ( bench, 3.0f );
	report.expect ( driving_body ( bench ).place.position.y > 0.58f, "a bike pulls away upright" );
	bench.car.steer = 0.3f;
	bench.car.throttle = 0.05f;
	driving_run_for ( bench, 3.0f );

	const physics::body& one = driving_body ( bench );
	stock::vector3 up = physics::pose_vector ( one.place, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 right = stock::normalize ( stock::cross ( one.velocity, { 0.0f, 1.0f, 0.0f } ) );
	float wanted = stock::length ( one.velocity ) * stock::abs ( one.angular_velocity.y ) / 9.81f;

	report.expect ( one.angular_velocity.y < -0.2f, stock::writer ( ).add ( "steered right it goes round to the right at " ).fixed ( bench.car.speed, 1 ).add ( " m/s, turning " ).fixed ( one.angular_velocity.y, 2 ).get ( ) );
	report.close ( static_cast < double > ( stock::dot ( up, right ) / up.y ), static_cast < double > ( wanted ), 0.06, "and leans in by its speed times its turn over gravity" );

}

void tests::driving_tests ( suite& into ) {

	into.add ( "driving_cars_rest_where_they_are_placed", driving_cars_rest_where_they_are_placed );
	into.add ( "driving_locked_wheels_stop_as_the_sums_say", driving_locked_wheels_stop_as_the_sums_say );
	into.add ( "driving_slow_cars_turn_on_their_circle", driving_slow_cars_turn_on_their_circle );
	into.add ( "driving_parked_cars_hold_on_slopes", driving_parked_cars_hold_on_slopes );
	into.add ( "driving_courses_end_alike_at_every_tick_rate", driving_courses_end_alike_at_every_tick_rate );
	into.add ( "driving_engines_shift_through_their_gears", driving_engines_shift_through_their_gears );
	into.add ( "driving_splits_share_the_torque", driving_splits_share_the_torque );
	into.add ( "driving_tracks_turn_on_the_spot", driving_tracks_turn_on_the_spot );
	into.add ( "driving_hovers_float_and_glide", driving_hovers_float_and_glide );
	into.add ( "driving_bikes_lean_into_curves", driving_bikes_lean_into_curves );
	into.add ( "driving_cars_push_the_ground_they_stand_on", driving_cars_push_the_ground_they_stand_on );

}