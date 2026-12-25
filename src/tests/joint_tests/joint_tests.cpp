#include "tests/joint_tests/joint_tests.h"
#include "tests/physics_tests/physics_tests.h"
#include "tests/solver_tests/solver_tests.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

void tests::joint_start ( joint_bench& bench, stock::vector3 gravity ) {

	physics::space_settings settings;
	physics::body_definition post;

	settings.gravity = gravity;
	physics::space_start ( bench.world, settings );
	post.kind = physics::body_kind::STATIC;
	post.has_shape = false;
	bench.post = physics::space_add_body ( bench.world, post );

}

int32_t tests::joint_ball ( joint_bench& bench, float x, float y, float z ) {

	int32_t made = solver_add ( bench.world, physics_sphere ( 0.5f ), physics_at ( x, y, z ), physics::body_kind::DYNAMIC );

	bench.world.bodies [ made ].angular_damping = 0.0f;

	return made;

}

physics::joint_definition tests::joint_between ( physics::joint_kind kind, int32_t a, int32_t b, stock::vector3 anchor ) {

	physics::joint_definition made;

	made.kind = kind;
	made.a = a;
	made.b = b;
	made.anchor = anchor;
	made.axis = { 0.0f, 0.0f, 1.0f };
	made.side = { 1.0f, 0.0f, 0.0f };

	return made;

}

float tests::joint_turn_z ( const joint_bench& bench, int32_t body ) {

	return solver_twist ( bench.world.bodies [ body ].place.rotation );

}

void tests::joint_cones_stop_a_swing_at_each_width ( check& report ) {

	const stock::vector3 pulls [ 2 ] = { { 0.0f, 0.0f, -9.81f }, { 0.0f, -9.81f, 0.0f } };
	const float widths [ 2 ] = { 0.3f, 0.8f };

	for ( int32_t i = 0; i < 2; i++ ) {

		joint_bench bench;

		joint_start ( bench, pulls [ i ] );

		int32_t arm = solver_add ( bench.world, physics_box ( 0.5f, 0.1f, 0.1f ), physics_at ( 0.5f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
		physics::joint_definition cone = joint_between ( physics::joint_kind::CONE, bench.post, arm, { 0.0f, 0.0f, 0.0f } );

		cone.axis = { 1.0f, 0.0f, 0.0f };
		cone.side = { 0.0f, 1.0f, 0.0f };
		cone.axes.swing [ 0 ] = widths [ 0 ];
		cone.axes.swing [ 1 ] = widths [ 1 ];
		physics::space_add_joint ( bench.world, cone );
		solver_run ( bench.world, 300 );

		stock::vector3 along = stock::rotate ( bench.world.bodies [ arm ].place.rotation, { 1.0f, 0.0f, 0.0f } );
		float swung = stock::acos ( along.x );
		stock::writer line;

		line.add ( "an arm hanging in an oval cone rests at the width of the side it falls to, " ).real ( widths [ i ] ).add ( ", got " ).real ( swung );
		report.expect ( physics_near ( swung, widths [ i ], 0.02f ), line.get ( ) );
		report.expect ( stock::length ( physics::pose_point ( bench.world.bodies [ arm ].place, { -0.5f, 0.0f, 0.0f } ) ) < 0.01f, "and its end stays on the anchor" );

	}

}

void tests::joint_cones_stop_a_twist_at_its_limit ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, 0.0f, 0.0f } );

	int32_t ball = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
	physics::joint_definition cone = joint_between ( physics::joint_kind::CONE, bench.post, ball, { 0.0f, 0.0f, 0.0f } );

	cone.axes.swing [ 0 ] = 0.5f;
	cone.axes.swing [ 1 ] = 0.5f;
	cone.limit = true;
	cone.lower = -0.2f;
	cone.upper = 0.4f;
	cone.motor = true;
	cone.motor_speed = 2.0f;
	cone.motor_most = 50.0f;

	int32_t link = physics::space_add_joint ( bench.world, cone );

	solver_run ( bench.world, 120 );

	float up = joint_turn_z ( bench, ball );

	physics::space_joint ( bench.world, link )->motor_speed = -2.0f;
	solver_run ( bench.world, 120 );

	float down = joint_turn_z ( bench, ball );
	stock::writer line;

	line.add ( "a motor twists a cone to its limits of 0.4 and -0.2 and no farther, got " ).real ( up ).add ( " and " ).real ( down );
	report.expect ( physics_near ( up, 0.4f, 0.02f ) && physics_near ( down, -0.2f, 0.02f ), line.get ( ) );

}

void tests::joint_poses_are_reached_and_held ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, -9.81f, 0.0f } );

	int32_t ball = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
	physics::joint_definition cone = joint_between ( physics::joint_kind::CONE, bench.post, ball, { 0.0f, 0.0f, 0.0f } );
	stock::quaternion wanted = stock::axis_angle ( stock::normalize ( stock::vector3 { 1.0f, 2.0f, 0.5f } ), 0.7f );

	cone.axes.pose = true;
	cone.axes.pose_hertz = 4.0f;
	cone.axes.pose_target = wanted;
	physics::space_add_joint ( bench.world, cone );
	solver_run ( bench.world, 120 );

	stock::writer line;
	float off = stock::angle_between ( bench.world.bodies [ ball ].place.rotation, wanted );

	line.add ( "a posed cone turns its body to the target and holds it there, off by " ).real ( off );
	report.expect ( off < 0.005f && stock::length ( bench.world.bodies [ ball ].angular_velocity ) < 0.01f, line.get ( ) );

}

void tests::joint_poses_push_no_harder_than_their_most ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, 0.0f, 0.0f } );

	int32_t ball = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
	physics::joint_definition cone = joint_between ( physics::joint_kind::CONE, bench.post, ball, { 0.0f, 0.0f, 0.0f } );
	float inertia = 0.4f * bench.world.bodies [ ball ].mass * 0.25f;

	cone.axes.pose = true;
	cone.axes.pose_hertz = 10.0f;
	cone.axes.pose_target = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 3.0f );
	cone.axes.pose_most = inertia;
	physics::space_add_joint ( bench.world, cone );
	solver_run ( bench.world, 60 );

	stock::writer line;
	float speed = bench.world.bodies [ ball ].angular_velocity.y;

	line.add ( "a pose allowed a torque equal to the inertia turns its body 1 rad/s faster each second, got " ).real ( speed );
	report.expect ( physics_near ( speed, 1.0f, 0.01f ), line.get ( ) );

}

void tests::joint_pulls_carry_a_body_to_its_target ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, 0.0f, 0.0f } );

	int32_t ball = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
	physics::joint_definition pull = joint_between ( physics::joint_kind::PULL, bench.post, ball, { 0.0f, 0.0f, 0.0f } );
	const float targets [ 3 ] = { 1.0f, 2.0f, -0.5f };

	for ( int32_t i = 0; i < 3; i++ ) {

		pull.axes.move_spring [ i ].on = true;
		pull.axes.move_spring [ i ].hertz = 2.0f;
		pull.axes.move_spring [ i ].target = targets [ i ];

	}

	pull.axes.pose = true;
	pull.axes.pose_hertz = 2.0f;
	pull.axes.pose_target = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 1.2f );
	physics::space_add_joint ( bench.world, pull );
	solver_run ( bench.world, 180 );
	report.expect ( physics_near ( bench.world.bodies [ ball ].place.position, { 1.0f, 2.0f, -0.5f }, 0.005f ), "a pull carries its body to the place it is given" );
	report.close ( joint_turn_z ( bench, ball ), 1.2, 0.005, "and turns it to the pose it is given" );

}

void tests::joint_wheels_ride_on_their_springs ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, -9.81f, 0.0f } );

	int32_t wheel = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
	physics::joint_definition axle = joint_between ( physics::joint_kind::WHEEL, bench.post, wheel, { 0.0f, 0.0f, 0.0f } );

	axle.side = { 0.0f, 1.0f, 0.0f };
	axle.hertz = 2.0f;
	axle.damping = 0.7f;
	axle.motor = true;
	axle.motor_speed = 10.0f;
	axle.motor_most = 1000.0f;

	int32_t link = physics::space_add_joint ( bench.world, axle );

	solver_run ( bench.world, 300 );

	const physics::body& one = bench.world.bodies [ wheel ];
	float stiffness = stock::tau_float * 2.0f;
	float sag = 9.81f / ( stiffness * stiffness );
	stock::writer line;

	line.add ( "a wheel on a 2 Hz spring sags by g over the square of its angular frequency, " ).real ( sag ).add ( " meters, got " ).real ( -one.place.position.y );
	report.expect ( physics_near ( -one.place.position.y, sag, 0.002f ), line.get ( ) );
	report.close ( one.angular_velocity.z, 10.0, 0.05, "while its motor spins it" );
	report.close ( physics::space_joint ( bench.world, link )->force, one.mass * 9.81f, one.mass * 0.05f, "and the joint reports the weight it carries" );

	joint_bench stopped;

	joint_start ( stopped, { 0.0f, -9.81f, 0.0f } );
	axle.b = joint_ball ( stopped, 0.0f, 0.0f, 0.0f );
	axle.a = stopped.post;
	axle.limit = true;
	axle.lower = -0.03f;
	axle.upper = 0.1f;
	physics::space_add_joint ( stopped.world, axle );
	solver_run ( stopped.world, 300 );
	report.close ( stopped.world.bodies [ axle.b ].place.position.y, -0.03, 0.002, "a shorter suspension stops at the end of its travel" );

}

void tests::joint_axes_hold_slide_and_stop_one_by_one ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, -9.81f, 0.0f } );

	int32_t cart = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
	physics::joint_definition rail = joint_between ( physics::joint_kind::PER_AXIS, bench.post, cart, { 0.0f, 0.0f, 0.0f } );

	rail.axes.move [ 0 ] = physics::axis_hold::LOOSE;
	rail.axes.move [ 1 ] = physics::axis_hold::RANGED;
	rail.axes.move_low [ 1 ] = -0.5f;
	rail.axes.move_high [ 1 ] = 0.2f;
	rail.axes.turn [ 0 ] = physics::axis_hold::HELD;
	rail.axes.turn [ 1 ] = physics::axis_hold::RANGED;
	rail.axes.swing [ 1 ] = 0.6f;
	physics::space_add_joint ( bench.world, rail );
	bench.world.bodies [ cart ].velocity = { 1.0f, 0.0f, 3.0f };
	bench.world.bodies [ cart ].angular_velocity = { 2.0f, 2.0f, 0.0f };
	solver_run ( bench.world, 120 );

	const physics::body& one = bench.world.bodies [ cart ];
	stock::vector3 along = stock::rotate ( one.place.rotation, { 0.0f, 0.0f, 1.0f } );

	report.close ( one.place.position.x, 2.0, 0.03, "a loose axis lets the body slide, two meters in two seconds at 1 m/s" );
	report.close ( one.place.position.y, -0.5, 0.01, "a ranged one stops it at the end of its range" );
	report.close ( one.place.position.z, 0.0, 0.01, "and a held one keeps it in place" );
	report.close ( along.y, 0.0, 0.01, "a held turn stays put" );
	report.expect ( stock::atan2 ( along.x, along.z ) < 0.62f, "while a ranged turn ends at its width" );

}

void tests::joint_gears_keep_their_ratio ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, 0.0f, 0.0f } );

	int32_t large = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
	int32_t small = joint_ball ( bench, 2.0f, 0.0f, 0.0f );
	physics::joint_definition hinge = joint_between ( physics::joint_kind::HINGE, bench.post, large, { 0.0f, 0.0f, 0.0f } );
	physics::joint_definition gear;

	hinge.motor = true;
	hinge.motor_speed = 1.0f;
	hinge.motor_most = JOINT_FIRM_MOTOR;
	gear.kind = physics::joint_kind::GEAR;
	gear.gears [ 0 ] = physics::space_add_joint ( bench.world, hinge );
	gear.gears [ 1 ] = physics::space_add_joint ( bench.world, joint_between ( physics::joint_kind::HINGE, bench.post, small, { 2.0f, 0.0f, 0.0f } ) );
	gear.teeth [ 0 ] = 20.0f;
	gear.teeth [ 1 ] = 10.0f;
	report.expect ( physics::space_add_joint ( bench.world, gear ) >= 0, "a gear joins two hinges" );
	solver_run ( bench.world, 60 );

	float driver = joint_turn_z ( bench, large );
	float driven = joint_turn_z ( bench, small );
	stock::writer line;

	line.add ( "20 teeth turning 10 teeth turn them twice as far the other way, turned " ).real ( driver ).add ( " and " ).real ( driven );
	report.expect ( physics_near ( driver, 1.0f, 0.02f ) && physics_near ( driven, -2.0f * driver, 0.005f ), line.get ( ) );
	solver_run ( bench.world, 1140 );

	float slip = stock::remainder ( 20.0f * joint_turn_z ( bench, large ) + 10.0f * joint_turn_z ( bench, small ), stock::tau_float );

	line.clear ( );
	line.add ( "and no tooth slips after twenty seconds, off by " ).real ( slip / stock::tau_float ).add ( " of a tooth" );
	report.expect ( stock::abs ( slip ) < 0.1f, line.get ( ) );
	gear.gears [ 1 ] = gear.gears [ 0 ];
	report.expect ( physics::space_add_joint ( bench.world, gear ) < 0, "a gear cannot join a hinge to itself" );

}

void tests::joint_racks_move_by_their_teeth ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, 0.0f, 0.0f } );

	int32_t pinion = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
	int32_t rack = joint_ball ( bench, 0.0f, 3.0f, 0.0f );
	physics::joint_definition hinge = joint_between ( physics::joint_kind::HINGE, bench.post, pinion, { 0.0f, 0.0f, 0.0f } );
	physics::joint_definition slider = joint_between ( physics::joint_kind::SLIDER, bench.post, rack, { 0.0f, 3.0f, 0.0f } );
	physics::joint_definition gear;

	hinge.motor = true;
	hinge.motor_speed = -stock::pi_float;
	hinge.motor_most = JOINT_FIRM_MOTOR;
	slider.axis = { 1.0f, 0.0f, 0.0f };
	slider.side = { 0.0f, 1.0f, 0.0f };
	gear.kind = physics::joint_kind::GEAR;
	gear.gears [ 0 ] = physics::space_add_joint ( bench.world, hinge );
	gear.gears [ 1 ] = physics::space_add_joint ( bench.world, slider );
	gear.teeth [ 0 ] = 20.0f;
	gear.teeth [ 1 ] = 10.0f;
	physics::space_add_joint ( bench.world, gear );
	solver_run ( bench.world, 120 );
	report.close ( bench.world.bodies [ rack ].place.position.x, 2.0, 0.03, "one turn of 20 teeth moves a rack of 10 teeth a meter by two meters" );

}

void tests::joint_cranks_moved_by_hand_drive_a_gear ( check& report ) {

	joint_bench bench;
	physics::body_definition crank;

	joint_start ( bench, { 0.0f, 0.0f, 0.0f } );
	crank.kind = physics::body_kind::KINEMATIC;
	crank.has_shape = false;
	crank.angular_velocity = { 0.0f, 0.0f, 1.0f };

	int32_t handle = physics::space_add_body ( bench.world, crank );
	int32_t wheel = joint_ball ( bench, 2.0f, 0.0f, 0.0f );
	physics::joint_definition gear;

	gear.kind = physics::joint_kind::GEAR;
	gear.gears [ 0 ] = physics::space_add_joint ( bench.world, joint_between ( physics::joint_kind::HINGE, bench.post, handle, { 0.0f, 0.0f, 0.0f } ) );
	gear.gears [ 1 ] = physics::space_add_joint ( bench.world, joint_between ( physics::joint_kind::HINGE, bench.post, wheel, { 2.0f, 0.0f, 0.0f } ) );
	physics::space_add_joint ( bench.world, gear );
	solver_run ( bench.world, 60 );
	report.close ( joint_turn_z ( bench, wheel ), -1.0, 0.02, "a crank that only its own speed moves turns the wheel geared to it" );

}

void tests::joint_gears_leave_with_the_hinge_they_ride ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, 0.0f, 0.0f } );

	physics::joint_definition gear;

	gear.kind = physics::joint_kind::GEAR;

	for ( int32_t g = 0; g < 2; g++ ) {

		float x = 2.0f * static_cast < float > ( g );

		gear.gears [ g ] = physics::space_add_joint ( bench.world, joint_between ( physics::joint_kind::HINGE, bench.post, joint_ball ( bench, x, 0.0f, 0.0f ), { x, 0.0f, 0.0f } ) );

	}

	int32_t made = physics::space_add_joint ( bench.world, gear );

	report.expect ( physics::space_remove_joint ( bench.world, gear.gears [ 1 ] ) && !physics::space_joint ( bench.world, made ), "removing a hinge removes the gear that rides on it" );
	report.expect ( physics::space_joint ( bench.world, gear.gears [ 0 ] ) != nullptr, "and leaves the other hinge" );

}

void tests::joint_breaks_past_its_strength ( check& report ) {

	const float shares [ 2 ] = { 1.5f, 0.5f };

	for ( float share : shares ) {

		joint_bench bench;

		joint_start ( bench, { 0.0f, -9.81f, 0.0f } );

		int32_t weight = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
		float load = bench.world.bodies [ weight ].mass * 9.81f;
		physics::joint_definition hook = joint_between ( physics::joint_kind::BALL, bench.post, weight, { 0.0f, 0.0f, 0.0f } );

		hook.strength = load * share;
		hook.key = 77;

		int32_t link = physics::space_add_joint ( bench.world, hook );
		int32_t breaks = 0;
		uint64_t key = 0;

		for ( int32_t tick = 0; tick < 60; tick++ ) {

			physics::space_step ( bench.world, SOLVER_STEP );
			breaks += bench.world.broken.count ( );

			if ( !bench.world.broken.empty ( ) )
				key = bench.world.broken [ 0 ].key;

		}

		float height = bench.world.bodies [ weight ].place.position.y;

		if ( share > 1.0f ) {

			report.expect ( breaks == 0 && height > -0.01f, "a joint half again as strong as its load holds it" );

		} else {

			report.expect ( breaks == 1 && key == 77 && !physics::space_joint ( bench.world, link ), "a joint half as strong as its load breaks once and says which it was" );
			report.expect ( height < -4.0f, "and lets the weight fall" );

		}

	}

}

void tests::joint_scene ( joint_bench& bench ) {

	joint_start ( bench, { 0.0f, -9.81f, 0.0f } );

	int32_t limb = solver_add ( bench.world, physics_box ( 0.5f, 0.1f, 0.1f ), physics_at ( 0.5f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t hand = solver_add ( bench.world, physics_box ( 0.3f, 0.1f, 0.1f ), physics_at ( 1.3f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
	physics::joint_definition cone = joint_between ( physics::joint_kind::CONE, bench.post, limb, { 0.0f, 0.0f, 0.0f } );
	physics::joint_definition axle = joint_between ( physics::joint_kind::WHEEL, bench.post, joint_ball ( bench, 4.0f, 0.0f, 0.0f ), { 4.0f, 0.0f, 0.0f } );
	physics::joint_definition pull = joint_between ( physics::joint_kind::PULL, bench.post, joint_ball ( bench, 7.0f, 0.0f, 0.0f ), { 7.0f, 0.0f, 0.0f } );
	physics::joint_definition rail = joint_between ( physics::joint_kind::PER_AXIS, bench.post, joint_ball ( bench, 10.0f, 0.0f, 0.0f ), { 10.0f, 0.0f, 0.0f } );
	physics::joint_definition gear;

	cone.axis = { 1.0f, 0.0f, 0.0f };
	cone.side = { 0.0f, 1.0f, 0.0f };
	cone.axes.swing [ 0 ] = 0.4f;
	cone.axes.swing [ 1 ] = 0.9f;
	cone.limit = true;
	cone.lower = -0.3f;
	cone.upper = 0.3f;
	physics::space_add_joint ( bench.world, cone );
	cone.a = limb;
	cone.b = hand;
	cone.anchor = { 1.0f, 0.0f, 0.0f };
	cone.axes.pose = true;
	cone.axes.pose_hertz = 3.0f;
	cone.axes.pose_most = 40.0f;
	cone.axes.pose_target = stock::axis_angle ( { 0.6f, 0.8f, 0.0f }, 0.5f );
	physics::space_add_joint ( bench.world, cone );
	axle.side = { 0.0f, 1.0f, 0.0f };
	axle.hertz = 2.0f;
	axle.damping = 0.3f;
	axle.motor = true;
	axle.motor_speed = 6.0f;
	axle.motor_most = 20.0f;
	gear.kind = physics::joint_kind::GEAR;
	gear.gears [ 0 ] = physics::space_add_joint ( bench.world, axle );
	gear.gears [ 1 ] = physics::space_add_joint ( bench.world, joint_between ( physics::joint_kind::HINGE, bench.post, joint_ball ( bench, 4.0f, 3.0f, 0.0f ), { 4.0f, 3.0f, 0.0f } ) );
	gear.teeth [ 0 ] = 12.0f;
	gear.teeth [ 1 ] = 30.0f;
	physics::space_add_joint ( bench.world, gear );
	pull.axes.move_spring [ 1 ].on = true;
	pull.axes.move_spring [ 1 ].hertz = 1.5f;
	pull.axes.move_spring [ 1 ].damping = 0.2f;
	physics::space_add_joint ( bench.world, pull );
	rail.axes.move [ 1 ] = physics::axis_hold::RANGED;
	rail.axes.move_low [ 1 ] = -0.4f;
	rail.axes.turn [ 0 ] = physics::axis_hold::RANGED;
	rail.axes.swing [ 0 ] = 0.2f;
	physics::space_add_joint ( bench.world, rail );
	bench.world.bodies [ rail.b ].angular_velocity = { 1.0f, 0.5f, 2.0f };

}

void tests::joint_memory_saves_and_resumes_the_same_step ( check& report ) {

	joint_bench first;
	joint_bench second;
	stock::list < uint8_t > contacts;
	stock::list < uint8_t > joints;

	joint_scene ( first );
	joint_scene ( second );
	solver_run ( first.world, 100 );

	for ( int32_t i = 0; i < first.world.bodies.count ( ); i++ ) {

		second.world.bodies [ i ] = first.world.bodies [ i ];
		physics::space_place_box ( second.world, i );

	}

	for ( int32_t j = 0; j < first.world.joints.count ( ); j++ )
		second.world.joints [ j ].phase = first.world.joints [ j ].phase;

	physics::space_save_contacts ( first.world, contacts );
	physics::space_save_joints ( first.world, joints );
	second.world.steps = first.world.steps;
	report.expect ( physics::space_hash ( first.world ) != physics::space_hash ( second.world ), "what joints remember is part of the state hash" );
	report.expect ( physics::space_load_contacts ( second.world, contacts.data ( ), contacts.count ( ) ) && physics::space_load_joints ( second.world, joints.data ( ), joints.count ( ) ), "saved joints load back" );
	report.expect ( physics::space_hash ( first.world ) == physics::space_hash ( second.world ), "and match the original" );
	solver_run ( first.world, 200 );
	solver_run ( second.world, 200 );

	uint64_t hash = physics::space_hash ( first.world );
	stock::writer line;

	report.expect ( hash == physics::space_hash ( second.world ), "then step on to the same bits" );
	line.add ( "which are the bits this test fixes for every system and build, got 0x" ).hex ( hash, 16 );
	report.expect ( hash == JOINT_SCENE_HASH, line.get ( ) );
	report.expect ( !physics::space_load_joints ( second.world, joints.data ( ), joints.count ( ) - 1 ), "a damaged joint record is refused" );

}

int32_t tests::joint_arm ( joint_bench& bench, physics::joint_kind kind, bool exact, float load ) {

	int32_t before = bench.post;

	for ( int32_t i = 0; i < 12; i++ ) {

		int32_t part = solver_add ( bench.world, physics_box ( 0.25f, 0.05f, 0.05f ), physics_at ( 0.25f + static_cast < float > ( i ) * 0.5f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
		physics::joint_definition made = joint_between ( kind, before, part, { static_cast < float > ( i ) * 0.5f, 0.0f, 0.0f } );

		made.exact = exact;
		physics::space_add_joint ( bench.world, made );
		before = part;

	}

	int32_t weight = joint_ball ( bench, 6.0f, 0.0f, 0.0f );
	physics::joint_definition held = joint_between ( kind, before, weight, { 6.0f, 0.0f, 0.0f } );

	bench.world.bodies [ weight ].mass = load;
	bench.world.bodies [ weight ].inverse_mass = 1.0f / load;
	held.exact = exact;
	physics::space_add_joint ( bench.world, held );

	return weight;

}

void tests::joint_exact_arms_do_not_sag ( check& report ) {

	float low [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		joint_bench bench;

		joint_start ( bench, { 0.0f, -9.81f, 0.0f } );

		int32_t weight = joint_arm ( bench, physics::joint_kind::FIXED, i == 1, 2000.0f );

		solver_run ( bench.world, 120 );
		low [ i ] = bench.world.bodies [ weight ].center.y;

	}

	stock::writer line;

	line.add ( "an arm of twelve light parts solved one joint at a time sags under two metric tons, got " ).real ( low [ 0 ] );
	report.expect ( low [ 0 ] < -0.5f, line.get ( ) );
	report.close ( static_cast < double > ( low [ 1 ] ), 0.0, 0.002, "solved together it holds them level" );

	joint_bench swing;

	joint_start ( swing, { 0.0f, -9.81f, 0.0f } );

	int32_t weight = joint_arm ( swing, physics::joint_kind::HINGE, true, 2000.0f );
	float lowest = 0.0f;
	float farthest = 0.0f;
	float highest = -10.0f;

	for ( int32_t i = 0; i < 300; i++ ) {

		solver_run ( swing.world, 1 );

		stock::vector3 at = swing.world.bodies [ weight ].center;

		lowest = stock::min ( lowest, at.y );
		farthest = stock::max ( farthest, stock::length ( at ) );

		if ( i > 150 && at.x < 0.0f )
			highest = stock::max ( highest, at.y );

	}

	report.close ( static_cast < double > ( farthest ), 6.0, 0.02, "a chain of hinges swings at its length" );
	report.close ( static_cast < double > ( lowest ), -6.0, 0.05, "down through the bottom" );
	report.expect ( highest > -0.6f, "and nearly as high on the other side" );

}

void tests::joint_exact_rings_and_branches_hold ( check& report ) {

	joint_bench bench;

	joint_start ( bench, { 0.0f, -9.81f, 0.0f } );

	int32_t hub = joint_ball ( bench, 0.0f, 0.0f, 0.0f );
	physics::joint_definition top = joint_between ( physics::joint_kind::BALL, bench.post, hub, { 0.0f, 2.0f, 0.0f } );
	int32_t ends [ 3 ] = { };

	top.exact = true;
	physics::space_add_joint ( bench.world, top );

	for ( int32_t i = 0; i < 3; i++ ) {

		float x = static_cast < float > ( i ) * 2.0f - 2.0f;

		ends [ i ] = joint_ball ( bench, x, -2.0f, 0.0f );
		bench.world.bodies [ ends [ i ] ].inverse_mass *= 0.02f;
		bench.world.bodies [ ends [ i ] ].mass *= 50.0f;

		physics::joint_definition link = joint_between ( physics::joint_kind::FIXED, hub, ends [ i ], { x, -1.0f, 0.0f } );

		link.exact = true;
		physics::space_add_joint ( bench.world, link );

	}

	physics::joint_definition across = joint_between ( physics::joint_kind::FIXED, ends [ 0 ], ends [ 2 ], { 0.0f, -2.0f, 0.0f } );

	across.exact = true;
	physics::space_add_joint ( bench.world, across );
	solver_run ( bench.world, 240 );

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::vector3 off = bench.world.bodies [ ends [ i ] ].center - stock::vector3 { static_cast < float > ( i ) * 2.0f - 2.0f, -2.0f, 0.0f };

		report.close ( static_cast < double > ( stock::length ( off ) ), 0.0, 0.005, "three heavy weights hang still from one light hub, two of them also joined to each other" );

	}

	int32_t together = 0;

	for ( const physics::joint& one : bench.world.joints )
		together += one.direct ? 1 : 0;

	report.same ( together, 4, "four joints are solved together and the one that closes the ring by itself" );

}

void tests::joint_exact_rods_bend_as_a_beam_does ( check& report ) {

	joint_bench bench;
	const int32_t count = 20;
	const float piece = 0.05f;
	const double stiff = 80.0;
	double wanted = 0.0;
	int32_t before = bench.post;

	joint_start ( bench, { 0.0f, -9.81f, 0.0f } );
	before = bench.post;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t part = solver_add ( bench.world, physics_box ( piece * 0.5f, 0.01f, 0.01f ), physics_at ( piece * ( static_cast < float > ( i ) + 0.5f ), 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
		physics::joint_definition made = joint_between ( physics::joint_kind::BALL, before, part, { piece * static_cast < float > ( i ), 0.0f, 0.0f } );
		double out = static_cast < double > ( count - i );

		made.exact = true;
		made.bend = static_cast < float > ( stiff );
		made.bend_damping = 4.0f;
		physics::space_add_joint ( bench.world, made );
		before = part;
		wanted += static_cast < double > ( bench.world.bodies [ part ].mass ) * 9.81 * 0.05 * out * out * 0.5 / stiff * 0.05 * out;

	}

	solver_run ( bench.world, 600 );

	double tip = -static_cast < double > ( physics::pose_point ( bench.world.bodies [ before ].place, { piece * 0.5f, 0.0f, 0.0f } ).y );

	report.close ( tip, wanted, wanted * 0.03, "a rod held at one end sags by the sum of what its weight bends each joint" );

}

int32_t tests::joint_bar ( joint_bench& bench, int32_t before, float x, const physics::joint_drive& drive ) {

	int32_t part = solver_add ( bench.world, physics_box ( 0.25f, 0.05f, 0.05f ), physics_at ( x + 0.25f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
	physics::joint_definition made = joint_between ( physics::joint_kind::HINGE, before, part, { x, 0.0f, 0.0f } );

	made.exact = true;
	made.settled = true;
	made.drive = drive;
	bench.world.bodies [ part ].angular_damping = 0.0f;
	bench.world.bodies [ part ].linear_damping = 0.0f;
	physics::space_add_joint ( bench.world, made );

	return part;

}

void tests::joint_drives_turn_as_their_springs_say ( check& report ) {

	joint_bench eased;
	physics::joint_drive drive;

	drive.on = true;
	drive.hertz = 1.0f;
	drive.target = 0.5f;
	joint_start ( eased, { } );

	int32_t part = joint_bar ( eased, eased.post, 0.0f, drive );

	solver_run ( eased.world, 15 );

	report.close ( static_cast < double > ( joint_turn_z ( eased, part ) ), 0.5 * ( 1.0 - 2.5707963 * 0.2078796 ), 0.01, "a one hertz drive with no overshoot has turned by 1 - (1 + w t) e^(-w t) of the way after a quarter second" );
	solver_run ( eased.world, 120 );
	report.close ( static_cast < double > ( joint_turn_z ( eased, part ) ), 0.5, 1.0e-3, "and stops at its target" );

	joint_bench weak;

	drive.target = 3.0f;
	drive.hertz = 20.0f;
	joint_start ( weak, { } );

	part = joint_bar ( weak, weak.post, 0.0f, drive );

	const physics::body& bar = weak.world.bodies [ part ];
	double inertia = 1.0 / static_cast < double > ( bar.inverse_inertia.columns [ 2 ].z ) + static_cast < double > ( bar.mass ) * 0.0625;

	weak.world.joints [ 0 ].drive.most = static_cast < float > ( inertia * 2.0 );
	solver_run ( weak.world, 60 );
	report.close ( static_cast < double > ( joint_turn_z ( weak, part ) ), 1.0, 0.02, "a drive that may push no harder than 2 radians a second squared turns its bar by one radian in a second" );

}

void tests::joint_drives_carry_what_hangs_on_them ( check& report ) {

	joint_bench bench;
	physics::joint_drive drive;
	int32_t before = 0;

	drive.on = true;
	drive.lifts = true;
	drive.hertz = 2.0f;
	joint_start ( bench, { 0.0f, -9.81f, 0.0f } );
	before = bench.post;

	for ( int32_t i = 0; i < 6; i++ )
		before = joint_bar ( bench, before, static_cast < float > ( i ) * 0.5f, drive );

	solver_run ( bench.world, 240 );
	report.close ( static_cast < double > ( bench.world.bodies [ before ].center.y ), 0.0, 1.0e-3, "six bars in a row stay level when every drive carries the weight beyond it" );

	for ( physics::joint& one : bench.world.joints )
		one.drive.lifts = false;

	physics::space_wake ( bench.world, before );
	solver_run ( bench.world, 240 );
	report.expect ( bench.world.bodies [ before ].center.y < -0.1f, "and hang from springs of two hertz when none does" );

	joint_bench lift;
	int32_t load = 0;

	joint_start ( lift, { 0.0f, -9.81f, 0.0f } );
	load = joint_ball ( lift, 0.0f, 0.0f, 0.0f );

	physics::joint_definition rail = joint_between ( physics::joint_kind::SLIDER, lift.post, load, { 0.0f, 0.0f, 0.0f } );

	rail.axis = { 0.0f, 1.0f, 0.0f };
	rail.exact = true;
	rail.settled = true;
	rail.drive = drive;
	rail.drive.target = 1.5f;
	physics::space_add_joint ( lift.world, rail );
	solver_run ( lift.world, 180 );

	stock::vector3 at = lift.world.bodies [ load ].center;

	report.close ( static_cast < double > ( at.y ), 1.5, 1.0e-3, "a slider's drive lifts its load a meter and a half" );
	report.close ( static_cast < double > ( stock::abs ( at.x ) + stock::abs ( at.z ) ), 0.0, 1.0e-5, "straight along its rail" );

}

void tests::joint_settled_chains_never_come_apart ( check& report ) {

	joint_bench bench;
	int32_t before = 0;
	float widest = 0.0f;

	joint_start ( bench, { 0.0f, -9.81f, 0.0f } );
	before = bench.post;

	for ( int32_t i = 0; i < 20; i++ )
		before = joint_bar ( bench, before, static_cast < float > ( i ) * 0.5f, physics::joint_drive ( ) );

	physics::body& last = bench.world.bodies [ before ];

	last.mass *= 1000.0f;
	last.inverse_mass /= 1000.0f;

	for ( int32_t tick = 0; tick < 300; tick++ ) {

		solver_run ( bench.world, 1 );

		for ( const physics::joint& one : bench.world.joints )
			widest = stock::max ( widest, stock::length ( physics::pose_point ( bench.world.bodies [ one.a ].place, one.local_anchor_a ) - physics::pose_point ( bench.world.bodies [ one.b ].place, one.local_anchor_b ) ) );

	}

	report.close ( static_cast < double > ( widest ), 0.0, 1.0e-5, "twenty swinging links with a thousand times their weight at the end stay on their pins to a hundredth of a millimeter" );

}

void tests::joint_exact_scene_ends_in_fixed_bits ( check& report ) {

	uint64_t hashes [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		joint_bench bench;
		jobs::pool workers;

		joint_start ( bench, { 0.0f, -9.81f, 0.0f } );
		joint_arm ( bench, physics::joint_kind::HINGE, true, 500.0f );
		joint_arm ( bench, physics::joint_kind::BALL, true, 20.0f );
		joint_arm ( bench, physics::joint_kind::FIXED, true, 90.0f );

		workers.start ( i == 0 ? 1 : 6 );

		for ( int32_t tick = 0; tick < 200; tick++ )
			physics::space_step ( bench.world, 1.0f / 60.0f, &workers );

		workers.stop ( );
		hashes [ i ] = physics::space_hash ( bench.world );

	}

	report.expect ( hashes [ 0 ] == hashes [ 1 ], "one worker and six give the same state" );
	report.expect ( hashes [ 0 ] == JOINT_EXACT_HASH, stock::writer ( ).add ( "and so does every system and build, " ).hex ( hashes [ 0 ], 16 ).get ( ) );

}

void tests::joint_tests ( suite& into ) {

	into.add ( "joint_exact_arms_do_not_sag", joint_exact_arms_do_not_sag );
	into.add ( "joint_exact_rings_and_branches_hold", joint_exact_rings_and_branches_hold );
	into.add ( "joint_exact_rods_bend_as_a_beam_does", joint_exact_rods_bend_as_a_beam_does );
	into.add ( "joint_drives_turn_as_their_springs_say", joint_drives_turn_as_their_springs_say );
	into.add ( "joint_drives_carry_what_hangs_on_them", joint_drives_carry_what_hangs_on_them );
	into.add ( "joint_settled_chains_never_come_apart", joint_settled_chains_never_come_apart );
	into.add ( "joint_exact_scene_ends_in_fixed_bits", joint_exact_scene_ends_in_fixed_bits );

	into.add ( "joint_cones_stop_a_swing_at_each_width", joint_cones_stop_a_swing_at_each_width );
	into.add ( "joint_cones_stop_a_twist_at_its_limit", joint_cones_stop_a_twist_at_its_limit );
	into.add ( "joint_poses_are_reached_and_held", joint_poses_are_reached_and_held );
	into.add ( "joint_poses_push_no_harder_than_their_most", joint_poses_push_no_harder_than_their_most );
	into.add ( "joint_pulls_carry_a_body_to_its_target", joint_pulls_carry_a_body_to_its_target );
	into.add ( "joint_wheels_ride_on_their_springs", joint_wheels_ride_on_their_springs );
	into.add ( "joint_axes_hold_slide_and_stop_one_by_one", joint_axes_hold_slide_and_stop_one_by_one );
	into.add ( "joint_gears_keep_their_ratio", joint_gears_keep_their_ratio );
	into.add ( "joint_racks_move_by_their_teeth", joint_racks_move_by_their_teeth );
	into.add ( "joint_cranks_moved_by_hand_drive_a_gear", joint_cranks_moved_by_hand_drive_a_gear );
	into.add ( "joint_gears_leave_with_the_hinge_they_ride", joint_gears_leave_with_the_hinge_they_ride );
	into.add ( "joint_breaks_past_its_strength", joint_breaks_past_its_strength );
	into.add ( "joint_memory_saves_and_resumes_the_same_step", joint_memory_saves_and_resumes_the_same_step );

}