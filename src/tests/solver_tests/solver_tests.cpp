#include "tests/solver_tests/solver_tests.h"
#include "tests/physics_tests/physics_tests.h"
#include "physics/dynamics/queries/queries.h"
#include "physics/dynamics/touching/touching.h"
#include "physics/dynamics/solving/solving.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "stock/strings/writer/writer.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

int32_t tests::solver_add ( physics::space& in, const physics::shape& form, physics::pose place, physics::body_kind kind ) {

	physics::body_definition made;

	made.kind = kind;
	made.position = place.position;
	made.rotation = place.rotation;
	made.collider = form;

	return physics::space_add_body ( in, made );

}

int32_t tests::solver_ground ( physics::space& in ) {

	return solver_add ( in, physics_box ( 20.0f, 0.5f, 20.0f ), physics_at ( 0.0f, -0.5f, 0.0f ), physics::body_kind::STATIC );

}

float tests::solver_twist ( stock::quaternion turn ) {

	stock::quaternion held = turn.w < 0.0f ? stock::quaternion { -turn.x, -turn.y, -turn.z, -turn.w } : turn;

	return 2.0f * stock::atan2 ( held.z, held.w );

}

void tests::solver_run ( physics::space& in, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ )
		physics::space_step ( in, SOLVER_STEP );

}

void tests::solver_scene ( physics::space& in ) {

	physics::space_settings settings;
	stock::list < stock::vector3 > points;
	stock::text why;
	physics::hull drum;

	physics::space_start ( in, settings );
	solver_ground ( in );

	for ( int32_t i = 0; i < 5; i++ )
		solver_add ( in, physics_box ( 0.5f, 0.5f, 0.5f ), physics_turned ( 0.02f * static_cast < float > ( i ), 0.5f + static_cast < float > ( i ), 0.0f, { 0.0f, 1.0f, 0.0f }, 0.1f * static_cast < float > ( i ) ), physics::body_kind::DYNAMIC );

	for ( int32_t i = 0; i < 6; i++ )
		solver_add ( in, physics_sphere ( 0.3f + 0.05f * static_cast < float > ( i ) ), physics_at ( 3.0f + 0.1f * static_cast < float > ( i ), 1.0f + 1.2f * static_cast < float > ( i ), 0.05f * static_cast < float > ( i ) ), physics::body_kind::DYNAMIC );

	for ( int32_t i = 0; i < 3; i++ )
		solver_add ( in, physics_capsule ( 0.25f, 0.5f ), physics_turned ( -3.0f, 1.0f + 1.5f * static_cast < float > ( i ), 0.0f, { 1.0f, 0.0f, 1.0f }, 0.7f * static_cast < float > ( i + 1 ) ), physics::body_kind::DYNAMIC );

	physics_cube_points ( 0.4f, points );

	physics::shape solid;
	int32_t cube = physics::space_add_hull ( in, points.data ( ), points.count ( ), why );

	solid.kind = physics::shape_kind::HULL;
	solid.hull = cube;
	solver_add ( in, solid, physics_turned ( 0.0f, 2.0f, 3.0f, { 1.0f, 1.0f, 0.0f }, 0.6f ), physics::body_kind::DYNAMIC );
	physics::hulls_prism ( 0.4f, 0.6f, 12, drum );
	solid.hull = physics::space_keep_hull ( in, stock::move ( drum ) );
	solver_add ( in, solid, physics_turned ( 0.3f, 4.0f, 3.0f, { 0.0f, 0.0f, 1.0f }, 1.2f ), physics::body_kind::DYNAMIC );

	physics::body_definition anchor;

	anchor.kind = physics::body_kind::STATIC;
	anchor.has_shape = false;
	anchor.position = { 6.0f, 4.0f, 0.0f };

	int32_t post = physics::space_add_body ( in, anchor );
	int32_t bob = solver_add ( in, physics_sphere ( 0.3f ), physics_at ( 7.5f, 4.0f, 0.5f ), physics::body_kind::DYNAMIC );
	int32_t arm = solver_add ( in, physics_box ( 0.6f, 0.1f, 0.1f ), physics_at ( 6.6f, 2.0f, 0.0f ), physics::body_kind::DYNAMIC );
	physics::joint_definition link;

	link.kind = physics::joint_kind::BALL;
	link.a = post;
	link.b = bob;
	link.anchor = { 6.0f, 4.0f, 0.0f };
	physics::space_add_joint ( in, link );

	anchor.position = { 6.0f, 2.0f, 0.0f };

	int32_t pin = physics::space_add_body ( in, anchor );

	link.kind = physics::joint_kind::HINGE;
	link.a = pin;
	link.b = arm;
	link.anchor = { 6.0f, 2.0f, 0.0f };
	link.axis = { 0.0f, 0.0f, 1.0f };
	link.motor = true;
	link.motor_speed = 1.5f;
	link.motor_most = 50.0f;
	physics::space_add_joint ( in, link );

}

void tests::solver_a_falling_ball_follows_gravity ( check& report ) {

	physics::space world;
	physics::space_settings settings;

	physics::space_start ( world, settings );

	int32_t ball = solver_add ( world, physics_sphere ( 0.5f ), physics_at ( 0.0f, 10.0f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t floating = solver_add ( world, physics_sphere ( 0.5f ), physics_at ( 5.0f, 10.0f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t pinned = solver_add ( world, physics_sphere ( 0.5f ), physics_at ( 10.0f, 10.0f, 0.0f ), physics::body_kind::DYNAMIC );

	world.bodies [ floating ].gravity_scale = 0.0f;
	world.bodies [ pinned ].locks = BODIES_LOCK_Y;
	solver_run ( world, 60 );

	double substeps = 240.0;
	double small = 1.0 / 240.0;
	double fallen = 9.81 * small * small * substeps * ( substeps + 1.0 ) * 0.5;

	report.close ( world.bodies [ ball ].place.position.y, 10.0 - fallen, 1.0e-3, "a ball falls by the integrated sum of its substeps" );
	report.close ( world.bodies [ ball ].velocity.y, -9.81, 1.0e-3, "and after a second it falls at 9.81 meters a second" );
	report.close ( world.bodies [ floating ].place.position.y, 10.0, 1.0e-6, "a ball with no gravity scale floats" );
	report.close ( world.bodies [ pinned ].place.position.y, 10.0, 1.0e-6, "and a ball locked in height stays at its height" );

}

void tests::solver_a_box_stack_settles_and_sleeps ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	int32_t boxes [ 10 ] = { };

	physics::space_start ( world, settings );
	solver_ground ( world );

	for ( int32_t i = 0; i < 10; i++ )
		boxes [ i ] = solver_add ( world, physics_box ( 0.5f, 0.5f, 0.5f ), physics_at ( 0.0f, 0.5f + static_cast < float > ( i ), 0.0f ), physics::body_kind::DYNAMIC );

	int32_t slept_at = -1;

	for ( int32_t tick = 0; tick < 600 && slept_at < 0; tick++ ) {

		physics::space_step ( world, SOLVER_STEP );

		bool all = true;

		for ( int32_t b : boxes )
			all = all && world.bodies [ b ].sleeping;

		if ( all )
			slept_at = tick;

	}

	const physics::body& top = world.bodies [ boxes [ 9 ] ];
	stock::writer line;

	line.add ( "a stack of ten boxes settles and every box sleeps within ten seconds, slept at tick " ).number ( slept_at );
	report.expect ( slept_at > 0, line.get ( ) );
	line.clear ( );
	line.add ( "the top box stays over the bottom one, at " ).fixed ( top.place.position.x, 4 ).add ( ", " ).fixed ( top.place.position.z, 4 );
	report.expect ( stock::abs ( top.place.position.x ) < 0.01f && stock::abs ( top.place.position.z ) < 0.01f, line.get ( ) );
	report.expect ( stock::abs ( top.place.position.y - 9.5f ) < 0.05f, "and the stack stands at its full height" );

}

void tests::solver_a_tall_stack_does_not_lean ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	int32_t top = SPACE_NONE;
	stock::writer line;

	physics::space_start ( world, settings );
	solver_ground ( world );

	for ( int32_t i = 0; i < 25; i++ )
		top = solver_add ( world, physics_box ( 0.5f, 0.5f, 0.5f ), physics_at ( 0.0f, 0.5f + static_cast < float > ( i ), 0.0f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 300 );

	stock::vector3 at = world.bodies [ top ].place.position;

	line.add ( "the top of 25 boxes stays within a millimeter of the middle, at " ).fixed ( at.x, 5 ).add ( ", " ).fixed ( at.z, 5 );
	report.expect ( stock::abs ( at.x ) < 0.001f && stock::abs ( at.z ) < 0.001f, line.get ( ) );
	report.expect ( world.bodies [ top ].sleeping, "and the stack sleeps within five seconds" );

}

void tests::solver_bounces_follow_restitution ( check& report ) {

	const float bounces [ 2 ] = { 0.5f, 0.0f };

	for ( float bounce : bounces ) {

		physics::space world;
		physics::space_settings settings;

		physics::space_start ( world, settings );
		solver_ground ( world );

		physics::shape ball = physics_sphere ( 0.5f );

		ball.restitution = bounce;

		int32_t one = solver_add ( world, ball, physics_at ( 0.0f, 5.5f, 0.0f ), physics::body_kind::DYNAMIC );
		float fastest = 0.0f;
		float rebound = 0.0f;
		float highest = 0.0f;
		bool up = false;

		for ( int32_t tick = 0; tick < 300; tick++ ) {

			float before = world.bodies [ one ].velocity.y;

			physics::space_step ( world, SOLVER_STEP );

			float after = world.bodies [ one ].velocity.y;

			if ( !up && before < 0.0f && after > 0.0f ) {

				up = true;
				fastest = -before;
				rebound = after;

			}

			if ( up && after > 0.0f )
				highest = stock::max ( highest, world.bodies [ one ].place.position.y - 0.5f );

		}

		stock::writer line;

		if ( bounce > 0.0f ) {

			line.add ( "a ball with restitution 0.5 leaves the ground at half its landing speed, landed at " ).real ( fastest ).add ( " and left at " ).real ( rebound );
			report.expect ( up && physics_near ( rebound / fastest, 0.5f, 0.03f ), line.get ( ) );
			line.clear ( );
			line.add ( "and climbs a quarter of the height it fell, climbed " ).real ( highest );
			report.expect ( physics_near ( highest, 1.25f, 0.12f ), line.get ( ) );

		} else {

			report.expect ( !up || rebound < 0.1f, "a ball with no restitution stays down" );

		}

	}

}

void tests::solver_friction_holds_and_slides_by_coulomb ( check& report ) {

	const float rubs [ 2 ] = { 0.6f, 0.1f };
	float slope = 20.0f * stock::pi_float / 180.0f;
	stock::vector3 up = { -stock::sin ( slope ), stock::cos ( slope ), 0.0f };
	stock::vector3 along = { stock::cos ( slope ), stock::sin ( slope ), 0.0f };

	for ( float rub : rubs ) {

		physics::space world;
		physics::space_settings settings;
		physics::shape ramp = physics_box ( 10.0f, 0.5f, 2.0f );
		physics::shape crate = physics_box ( 0.25f, 0.25f, 0.25f );

		ramp.friction = rub;
		crate.friction = rub;
		physics::space_start ( world, settings );
		solver_add ( world, ramp, physics_turned ( 0.0f, 0.0f, 0.0f, { 0.0f, 0.0f, 1.0f }, slope ), physics::body_kind::STATIC );

		stock::vector3 start = up * 0.75f;
		int32_t one = solver_add ( world, crate, physics_turned ( start.x, start.y, start.z, { 0.0f, 0.0f, 1.0f }, slope ), physics::body_kind::DYNAMIC );

		solver_run ( world, 60 );

		float speed = stock::dot ( world.bodies [ one ].velocity, along );
		float moved = stock::dot ( world.bodies [ one ].place.position - start, along );
		stock::writer line;

		if ( rub > 0.5f ) {

			line.add ( "a box on a 20 degree slope with friction 0.6 holds still, moved " ).real ( moved );
			report.expect ( stock::abs ( moved ) < 0.01f, line.get ( ) );

		} else {

			float wanted = 9.81f * ( stock::sin ( slope ) - rub * stock::cos ( slope ) );

			line.add ( "a box on a 20 degree slope with friction 0.1 slides at g ( sin - mu cos ), wanted " ).real ( -wanted ).add ( " got " ).real ( speed );
			report.expect ( physics_near ( -speed, wanted, wanted * 0.05f ), line.get ( ) );

		}

	}

}

void tests::solver_friction_is_whole_on_bodies_held_to_a_plane ( check& report ) {

	const stock::vector3 axis = { 0.0f, 0.0f, 1.0f };

	for ( int32_t i = 0; i < 6; i++ ) {

		bool first = i % 2 == 1;
		bool sideways = i / 2 == 1;
		float slope = i / 2 == 2 ? stock::pi_float * 0.25f : 0.0f;
		stock::vector3 up = { -stock::sin ( slope ), stock::cos ( slope ), 0.0f };
		stock::vector3 along = sideways ? axis : stock::vector3 { -stock::cos ( slope ), -stock::sin ( slope ), 0.0f };
		physics::space world;
		physics::shape ramp = physics_box ( 20.0f, 0.5f, 20.0f );
		physics::body_definition crate;
		int32_t one = 0;

		physics::space_start ( world, physics::space_settings ( ) );
		ramp.friction = 0.5f;
		crate.collider = physics_box ( 0.5f, 0.5f, 0.5f );
		crate.collider.friction = 0.5f;
		crate.position = up;
		crate.rotation = stock::axis_angle ( axis, slope + 0.00002f );
		crate.velocity = along * ( slope > 0.0f ? 0.0f : 3.0f );
		crate.locks = sideways ? BODIES_LOCK_X : BODIES_PLANE;

		if ( first )
			one = physics::space_add_body ( world, crate );

		solver_add ( world, ramp, physics_turned ( 0.0f, 0.0f, 0.0f, axis, slope ), physics::body_kind::STATIC );

		if ( !first )
			one = physics::space_add_body ( world, crate );

		solver_run ( world, 60 );

		float moved = stock::dot ( world.bodies [ one ].place.position - up, along );
		float wanted = slope > 0.0f ? 1.734f : 0.917f;
		stock::writer line;

		line.add ( slope > 0.0f ? "let go on a 45 degree slope" : "sent off at 3 m/s on level ground" ).add ( sideways ? ", held from moving sideways" : ", held to a plane" ).add ( first ? " and made before the ground" : "" ).add ( ", a box with friction 0.5 moves " ).fixed ( wanted, 3 ).add ( " m in a second, got " ).fixed ( moved, 3 );
		report.expect ( physics_near ( moved, wanted, 0.04f ), line.get ( ) );

	}

}

void tests::solver_ball_and_distance_joints_keep_their_length ( check& report ) {

	const physics::joint_kind kinds [ 2 ] = { physics::joint_kind::BALL, physics::joint_kind::DISTANCE };

	for ( physics::joint_kind kind : kinds ) {

		physics::space world;
		physics::space_settings settings;
		physics::body_definition anchor;
		physics::joint_definition link;

		physics::space_start ( world, settings );
		anchor.kind = physics::body_kind::STATIC;
		anchor.has_shape = false;
		anchor.position = { 0.0f, 5.0f, 0.0f };

		int32_t post = physics::space_add_body ( world, anchor );
		int32_t bob = solver_add ( world, physics_sphere ( 0.25f ), physics_at ( 2.0f, 5.0f, 0.0f ), physics::body_kind::DYNAMIC );

		link.kind = kind;
		link.a = post;
		link.b = bob;
		link.anchor = { 0.0f, 5.0f, 0.0f };
		link.anchor_b = { 2.0f, 5.0f, 0.0f };
		physics::space_add_joint ( world, link );

		float worst = 0.0f;
		float lowest = 5.0f;

		for ( int32_t tick = 0; tick < 180; tick++ ) {

			physics::space_step ( world, SOLVER_STEP );

			stock::vector3 reach = world.bodies [ bob ].place.position - stock::vector3 { 0.0f, 5.0f, 0.0f };

			worst = stock::max ( worst, stock::abs ( stock::length ( reach ) - 2.0f ) );
			lowest = stock::min ( lowest, world.bodies [ bob ].place.position.y );

		}

		stock::writer line;

		line.add ( kind == physics::joint_kind::BALL ? "a ball joint " : "a distance joint " ).add ( "keeps a swinging weight two meters from its post, off by at most " ).real ( worst );
		report.expect ( worst < 0.02f, line.get ( ) );
		report.expect ( lowest < 3.2f, "and the weight swings down under gravity" );

	}

}

void tests::solver_hinges_stop_at_limits_and_turn_with_motors ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::body_definition anchor;
	physics::joint_definition link;

	physics::space_start ( world, settings );
	anchor.kind = physics::body_kind::STATIC;
	anchor.has_shape = false;

	int32_t post = physics::space_add_body ( world, anchor );
	int32_t arm = solver_add ( world, physics_box ( 1.0f, 0.1f, 0.1f ), physics_at ( 1.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );

	link.kind = physics::joint_kind::HINGE;
	link.a = post;
	link.b = arm;
	link.axis = { 0.0f, 0.0f, 1.0f };
	link.limit = true;
	link.lower = -0.5f;
	link.upper = 0.5f;
	physics::space_add_joint ( world, link );

	float lowest = 0.0f;
	float worst_pin = 0.0f;

	for ( int32_t tick = 0; tick < 180; tick++ ) {

		physics::space_step ( world, SOLVER_STEP );
		lowest = stock::min ( lowest, solver_twist ( world.bodies [ arm ].place.rotation ) );

		stock::vector3 pin = physics::pose_point ( world.bodies [ arm ].place, { -1.0f, 0.0f, 0.0f } );

		worst_pin = stock::max ( worst_pin, stock::length ( pin ) );

	}

	float resting = solver_twist ( world.bodies [ arm ].place.rotation );
	stock::vector3 axis = stock::rotate ( world.bodies [ arm ].place.rotation, { 0.0f, 0.0f, 1.0f } );
	stock::writer line;

	line.add ( "a hinged arm falls to its lower limit of -0.5 and rests there, rests at " ).real ( resting ).add ( ", lowest " ).real ( lowest );
	report.expect ( physics_near ( resting, -0.5f, 0.02f ) && lowest > -0.56f, line.get ( ) );
	report.expect ( worst_pin < 0.01f && physics_near ( axis, { 0.0f, 0.0f, 1.0f }, 1.0e-3f ), "and its end stays on the pin, turning only about the hinge axis" );

	physics::space spin;

	physics::space_start ( spin, settings );
	post = physics::space_add_body ( spin, anchor );
	arm = solver_add ( spin, physics_box ( 1.0f, 0.1f, 0.1f ), physics_at ( 1.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
	spin.bodies [ arm ].gravity_scale = 0.0f;
	link.a = post;
	link.b = arm;
	link.limit = false;
	link.motor = true;
	link.motor_speed = 2.0f;
	link.motor_most = 1000.0f;
	physics::space_add_joint ( spin, link );
	solver_run ( spin, 60 );
	line.clear ( );
	line.add ( "a hinge motor turns its arm at the speed it is set to, 2 rad/s, got " ).real ( spin.bodies [ arm ].angular_velocity.z );
	report.expect ( physics_near ( spin.bodies [ arm ].angular_velocity.z, 2.0f, 0.02f ), line.get ( ) );

	physics::space weak;

	physics::space_start ( weak, settings );
	post = physics::space_add_body ( weak, anchor );
	arm = solver_add ( weak, physics_box ( 1.0f, 0.1f, 0.1f ), physics_at ( 1.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
	weak.bodies [ arm ].gravity_scale = 0.0f;
	link.a = post;
	link.b = arm;
	link.motor_most = 1.0f;
	physics::space_add_joint ( weak, link );
	solver_run ( weak, 30 );

	float inertia = 1.0f / weak.bodies [ arm ].inverse_inertia.columns [ 2 ].z + weak.bodies [ arm ].mass;
	float wanted = 1.0f / inertia * 0.5f;

	line.clear ( );
	line.add ( "a motor with a torque limit speeds up no faster than its torque allows, wanted " ).real ( wanted ).add ( " got " ).real ( weak.bodies [ arm ].angular_velocity.z );
	report.expect ( physics_near ( weak.bodies [ arm ].angular_velocity.z, wanted, wanted * 0.05f ), line.get ( ) );

}

void tests::solver_sliders_and_fixed_joints_hold ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::body_definition anchor;
	physics::joint_definition link;

	physics::space_start ( world, settings );
	anchor.kind = physics::body_kind::STATIC;
	anchor.has_shape = false;

	int32_t post = physics::space_add_body ( world, anchor );
	int32_t cart = solver_add ( world, physics_box ( 0.2f, 0.2f, 0.2f ), physics_at ( 0.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );

	link.kind = physics::joint_kind::SLIDER;
	link.a = post;
	link.b = cart;
	link.axis = { 1.0f, 0.0f, 0.0f };
	link.limit = true;
	link.lower = -1.0f;
	link.upper = 1.0f;
	physics::space_add_joint ( world, link );
	world.bodies [ cart ].velocity = { 3.0f, 0.0f, 0.0f };
	world.bodies [ cart ].angular_velocity = { 0.0f, 2.0f, 1.0f };
	solver_run ( world, 120 );

	const physics::body& moved = world.bodies [ cart ];
	stock::writer line;

	line.add ( "a slider lets its cart run along the axis to its limit and no farther, at " ).real ( moved.place.position.x );
	report.expect ( physics_near ( moved.place.position.x, 1.0f, 0.03f ), line.get ( ) );
	report.expect ( stock::abs ( moved.place.position.y ) < 0.01f && stock::abs ( moved.place.position.z ) < 0.01f, "while gravity cannot pull it off the axis" );
	report.expect ( stock::abs ( moved.place.rotation.w ) > 0.9999f, "and it cannot turn" );

	physics::space weld;

	physics::space_start ( weld, settings );
	anchor.position = { 0.0f, 3.0f, 0.0f };
	post = physics::space_add_body ( weld, anchor );

	int32_t held = solver_add ( weld, physics_box ( 0.5f, 0.1f, 0.1f ), physics_at ( 1.0f, 3.0f, 0.0f ), physics::body_kind::DYNAMIC );

	link = physics::joint_definition ( );
	link.kind = physics::joint_kind::FIXED;
	link.a = post;
	link.b = held;
	link.anchor = { 0.0f, 3.0f, 0.0f };
	physics::space_add_joint ( weld, link );
	solver_run ( weld, 120 );

	float sag = stock::length ( weld.bodies [ held ].place.position - stock::vector3 { 1.0f, 3.0f, 0.0f } );

	line.clear ( );
	line.add ( "a fixed joint holds a beam out from its post against gravity, sagging " ).real ( sag );
	report.expect ( sag < 0.02f && stock::abs ( weld.bodies [ held ].place.rotation.w ) > 0.9998f, line.get ( ) );

}

void tests::solver_springs_swing_at_their_frequency ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::body_definition anchor;
	physics::joint_definition link;

	settings.gravity = { 0.0f, 0.0f, 0.0f };
	physics::space_start ( world, settings );
	anchor.kind = physics::body_kind::STATIC;
	anchor.has_shape = false;

	int32_t post = physics::space_add_body ( world, anchor );
	int32_t weight = solver_add ( world, physics_sphere ( 0.1f ), physics_at ( 3.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );

	link.kind = physics::joint_kind::SPRING;
	link.a = post;
	link.b = weight;
	link.anchor_b = { 3.0f, 0.0f, 0.0f };
	link.length = 2.0f;
	link.hertz = 1.0f;
	link.damping = 0.0f;
	physics::space_add_joint ( world, link );

	float shortest = 10.0f;
	int32_t shortest_at = 0;

	for ( int32_t tick = 0; tick < 60; tick++ ) {

		physics::space_step ( world, SOLVER_STEP );

		float length = world.bodies [ weight ].place.position.x;

		if ( length < shortest ) {

			shortest = length;
			shortest_at = tick + 1;

		}

	}

	stock::writer line;

	line.add ( "a 1 Hz spring stretched by a meter swings through its rest length and back in a second, shortest at tick " ).number ( shortest_at ).add ( " with length " ).real ( shortest );
	report.expect ( shortest_at >= 27 && shortest_at <= 33 && shortest < 1.2f, line.get ( ) );
	report.expect ( world.bodies [ weight ].place.position.x > 2.6f, "and comes back nearly to where it started" );

}

void tests::solver_islands_wake_when_touched ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	int32_t boxes [ 3 ] = { };

	physics::space_start ( world, settings );
	solver_ground ( world );

	for ( int32_t i = 0; i < 3; i++ )
		boxes [ i ] = solver_add ( world, physics_box ( 0.5f, 0.5f, 0.5f ), physics_at ( 0.0f, 0.5f + static_cast < float > ( i ), 0.0f ), physics::body_kind::DYNAMIC );

	int32_t lone = solver_add ( world, physics_box ( 0.5f, 0.5f, 0.5f ), physics_at ( 5.0f, 0.5f, 0.0f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 120 );
	report.expect ( world.bodies [ boxes [ 0 ] ].sleeping && world.bodies [ boxes [ 2 ] ].sleeping && world.bodies [ lone ].sleeping, "resting boxes fall asleep" );

	int32_t ball = solver_add ( world, physics_sphere ( 0.3f ), physics_at ( 0.0f, 4.0f, 0.0f ), physics::body_kind::DYNAMIC );

	world.bodies [ ball ].velocity = { 0.0f, -3.0f, 0.0f };

	bool woke = false;

	for ( int32_t tick = 0; tick < 30; tick++ ) {

		physics::space_step ( world, SOLVER_STEP );
		woke = woke || ( !world.bodies [ boxes [ 0 ] ].sleeping && !world.bodies [ boxes [ 2 ] ].sleeping );

	}

	report.expect ( woke, "a ball landing on the stack wakes every box in it" );
	report.expect ( world.bodies [ lone ].sleeping, "but not a box it never touches" );

}

void tests::solver_rests_until_something_changes ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	int32_t boxes [ 4 ] = { };
	stock::list < uint8_t > before;
	stock::list < uint8_t > after;
	int32_t quiet = 0;

	physics::space_start ( world, settings );
	solver_ground ( world );

	for ( int32_t i = 0; i < 4; i++ )
		boxes [ i ] = solver_add ( world, physics_box ( 0.5f, 0.5f, 0.5f ), physics_at ( 0.0f, 0.5f + static_cast < float > ( i ), 0.0f ), physics::body_kind::DYNAMIC );

	physics::space_step ( world, SOLVER_STEP );
	report.expect ( !world.quiet, "a falling stack is worked on" );
	solver_run ( world, 180 );

	stock::vector3 top = world.bodies [ boxes [ 3 ] ].place.position;
	int64_t steps = world.steps;

	physics::space_save_contacts ( world, before );

	for ( int32_t tick = 0; tick < 60; tick++ ) {

		physics::space_step ( world, SOLVER_STEP );
		quiet += world.quiet ? 1 : 0;

	}

	physics::shape watch = physics_box ( 1.0f, 0.5f, 1.0f );

	physics::space_save_contacts ( world, after );
	report.same ( quiet, 60, "one that sleeps is left alone every tick" );
	report.expect ( world.steps == steps + 60 && world.bodies [ boxes [ 3 ] ].place.position == top && before.count ( ) == after.count ( ) && stock::bytes_equal ( before.data ( ), after.data ( ), before.count ( ) ), "and keeps its place and its contacts to the bit" );
	watch.sensor = true;

	int32_t gate = solver_add ( world, watch, physics_at ( 0.0f, 1.5f, 0.0f ), physics::body_kind::STATIC );

	physics::space_step ( world, SOLVER_STEP );
	report.expect ( !world.quiet && world.bodies [ boxes [ 3 ] ].sleeping, "a tick after something is put into the world is worked on, and a sensor wakes nothing" );
	physics::space_remove_body ( world, gate );
	physics::space_step ( world, SOLVER_STEP );
	physics::space_remove_body ( world, boxes [ 0 ] );
	physics::space_step ( world, SOLVER_STEP );
	report.expect ( !world.quiet && !world.bodies [ boxes [ 3 ] ].sleeping, "with the lowest box gone all of it wakes in the next tick" );
	solver_run ( world, 180 );
	report.close ( world.bodies [ boxes [ 3 ] ].place.position.y, top.y - 1.0f, 0.02, "and comes down by one box" );

	int32_t lift = solver_add ( world, physics_box ( 1.0f, 0.1f, 1.0f ), physics_at ( 8.0f, 5.0f, 0.0f ), physics::body_kind::KINEMATIC );

	physics::space_step ( world, SOLVER_STEP );
	report.expect ( !world.quiet && world.bodies [ lift ].alive, "a body that is moved by the game is looked at every tick" );

}

void tests::solver_sensors_see_what_already_sleeps ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::shape watch = physics_box ( 1.0f, 1.0f, 1.0f );

	physics::space_start ( world, settings );
	solver_ground ( world );

	int32_t box = solver_add ( world, physics_box ( 0.5f, 0.5f, 0.5f ), physics_at ( 0.0f, 0.5f, 0.0f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 180 );
	report.expect ( world.bodies [ box ].sleeping, "a box on the ground sleeps" );
	watch.sensor = true;
	watch.layer = 1;

	physics::body_definition placed;

	placed.kind = physics::body_kind::STATIC;
	placed.position = { 0.0f, 1.0f, 0.0f };
	placed.collider = watch;

	int32_t gate = physics::space_add_body ( world, placed );

	physics::space_step ( world, SOLVER_STEP );
	report.expect ( world.events.count ( ) == 1 && world.events [ 0 ].sensor && world.events [ 0 ].begin, "a sensor put over it reports it at once" );

	int32_t more = 0;

	for ( int32_t tick = 0; tick < 30; tick++ ) {

		physics::space_place_all ( world );
		physics::space_step ( world, SOLVER_STEP );
		more += world.events.count ( );

	}

	report.same ( more, 0, "and once only, also when every body is looked at anew" );
	world.settings.layers [ 1 ] = 0xFFFFFFFEu;
	physics::space_place_all ( world );
	physics::space_step ( world, SOLVER_STEP );
	report.expect ( world.events.count ( ) == 1 && world.events [ 0 ].sensor && !world.events [ 0 ].begin, "set on layers that do not touch, it reports the end" );
	world.settings.layers [ 1 ] = 0xFFFFFFFFu;
	physics::space_place_all ( world );
	physics::space_step ( world, SOLVER_STEP );
	report.expect ( world.events.count ( ) == 1 && world.events [ 0 ].sensor && world.events [ 0 ].begin, "and set back, that they touch again" );
	placed.position.x = 6.0f;
	physics::space_set_body ( world, gate, placed );
	physics::space_step ( world, SOLVER_STEP );
	report.expect ( world.events.count ( ) == 1 && world.events [ 0 ].sensor && !world.events [ 0 ].begin, "taken away it reports the end" );
	physics::space_step ( world, SOLVER_STEP );
	report.expect ( world.events.empty ( ) && world.quiet && world.bodies [ box ].sleeping, "and the box has slept all along" );

}

bool tests::solver_pairs_are_whole ( physics::space& in ) {

	int32_t wanted = 0;

	physics::space_prepare ( in );
	physics::touching_find_pairs ( in, nullptr );

	for ( int32_t a = 0; a < in.bodies.count ( ); a++ )
		for ( int32_t b = a + 1; b < in.bodies.count ( ); b++ )
			if ( ( physics::touching_looks ( in.bodies [ a ] ) || physics::touching_looks ( in.bodies [ b ] ) ) && in.bodies [ a ].alive && in.bodies [ b ].alive && physics::bounds_overlap ( in.bodies [ a ].box, in.bodies [ b ].box ) && physics::touching_allowed ( in, a, b ) )
				wanted++;

	for ( int32_t p = 0; p < in.room.pairs.count ( ); p++ ) {

		const physics::body_pair& pair = in.room.pairs [ p ];

		if ( !physics::bounds_overlap ( in.bodies [ pair.a ].box, in.bodies [ pair.b ].box ) || ( p > 0 && in.room.pairs [ p - 1 ].a == pair.a && in.room.pairs [ p - 1 ].b == pair.b ) )
			return false;

	}

	return in.room.pairs.count ( ) == wanted;

}

void tests::solver_pairs_are_whole_whatever_changes ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	stock::random_state dice = stock::random_seeded ( 47 );
	stock::list < int32_t > there;
	int32_t wrong = 0;
	int32_t most = 0;

	physics::space_start ( world, settings );
	solver_ground ( world );

	for ( int32_t tick = 0; tick < 400; tick++ ) {

		int32_t changes = tick < 80 ? 2 : static_cast < int32_t > ( stock::random_below ( dice, 3 ) );

		for ( int32_t c = 0; c < changes; c++ ) {

			uint32_t what = tick < 80 ? 0 : stock::random_below ( dice, 5 );
			int32_t slot = there.empty ( ) ? 0 : static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( there.count ( ) ) ) );
			physics::body_definition made;

			made.kind = static_cast < physics::body_kind > ( stock::random_below ( dice, 3 ) );
			made.has_shape = !stock::random_chance ( dice, 0.1f );
			made.position = { stock::random_between ( dice, -4.0f, 4.0f ), stock::random_between ( dice, 0.5f, 5.0f ), stock::random_between ( dice, -4.0f, 4.0f ) };
			made.collider = physics_box ( 0.5f, 0.5f, 0.5f );

			if ( what == 0 || there.empty ( ) ) {

				there.push ( physics::space_add_body ( world, made ) );

			} else if ( what == 1 ) {

				physics::space_remove_body ( world, there [ slot ] );
				there.remove_fast ( slot );

			} else if ( what == 2 ) {

				physics::space_set_body ( world, there [ slot ], made );

			} else {

				physics::space_set_pose ( world, there [ slot ], physics_at ( made.position.x, made.position.y, made.position.z ) );

			}

		}

		if ( tick == 200 ) {

			physics::space kept = world;

			world = kept;

		}

		wrong += solver_pairs_are_whole ( world ) ? 0 : 1;
		most = stock::max ( most, world.room.pairs.count ( ) );
		physics::space_step ( world, SOLVER_STEP );

	}

	report.expect ( most > 100, "bodies in a heap come, go, turn into other kinds and move" );
	report.same ( wrong, 0, "in each of 400 ticks the pairs looked at are the ones found by trying every two bodies" );

}

void tests::solver_kept_pairs_change_no_bits ( check& report ) {

	physics::space straight;
	physics::space searched;
	physics::space loaded;
	stock::list < uint8_t > saved;
	int32_t apart = 0;

	solver_crowd ( straight );
	solver_crowd ( searched );
	solver_crowd ( loaded );

	for ( int32_t tick = 0; tick < 120; tick++ ) {

		searched.room.near_known = false;
		physics::space_step ( straight, SOLVER_STEP );
		physics::space_step ( searched, SOLVER_STEP );
		apart += physics::space_hash ( straight ) == physics::space_hash ( searched ) ? 0 : 1;

	}

	physics::space halfway = straight;

	for ( int32_t i = 0; i < straight.bodies.count ( ); i++ ) {

		physics::body& to = loaded.bodies [ i ];
		int32_t proxy = to.proxy;

		to = straight.bodies [ i ];
		to.proxy = proxy;
		physics::space_place_box ( loaded, i );

	}

	loaded.joints = straight.joints;
	loaded.steps = straight.steps;
	physics::space_save_contacts ( straight, saved );
	physics::space_load_contacts ( loaded, saved.data ( ), saved.count ( ) );
	solver_run ( straight, 120 );
	solver_run ( loaded, 120 );

	uint64_t hash = physics::space_hash ( straight );

	report.same ( apart, 0, "in each of 120 ticks a crowd does the same to the bit whether near bodies are kept or searched for anew" );
	report.expect ( physics::space_hash ( loaded ) == hash, "loaded halfway into a space that never ran, it ends in the bits it ends in when it runs through" );
	straight = halfway;
	solver_run ( straight, 120 );
	report.expect ( physics::space_hash ( straight ) == hash, "and so it does when it is taken back halfway and run again" );

}

void tests::solver_sleepers_give_way_the_tick_they_are_struck ( check& report ) {

	for ( int32_t i = 0; i < 8; i++ ) {

		physics::space world;
		physics::space_settings settings;

		settings.gravity = { 0.0f, 0.0f, 0.0f };
		physics::space_start ( world, settings );

		float gap = 0.4f + static_cast < float > ( i ) * 0.01f;
		int32_t rests = solver_add ( world, physics_sphere ( 0.5f ), physics_at ( 1.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );

		solver_run ( world, 60 );

		bool slept = world.bodies [ rests ].sleeping;
		int32_t comes = solver_add ( world, physics_sphere ( 0.5f ), physics_at ( -gap, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
		float mass = world.bodies [ comes ].mass;

		world.bodies [ comes ].velocity = { 5.0f, 0.0f, 0.0f };
		solver_run ( world, 20 );

		float carried = mass * ( world.bodies [ comes ].velocity.x + world.bodies [ rests ].velocity.x );
		stock::writer line;

		line.add ( "a ball that meets a sleeping one from " ).real ( gap ).add ( " away passes its motion on and loses none, got " ).real ( carried / mass ).add ( " of 5" );
		report.expect ( slept && carried > mass * 4.7f && world.bodies [ rests ].velocity.x > 2.3f, line.get ( ) );

	}

}

void tests::solver_events_report_begin_and_end ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::shape ball = physics_sphere ( 0.5f );
	physics::shape gate = physics_box ( 1.0f, 0.2f, 1.0f );

	ball.restitution = 0.9f;
	gate.sensor = true;
	physics::space_start ( world, settings );

	int32_t ground = solver_ground ( world );
	int32_t one = solver_add ( world, ball, physics_at ( 0.0f, 4.0f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t sensor = solver_add ( world, gate, physics_at ( 0.0f, 2.5f, 0.0f ), physics::body_kind::STATIC );
	int32_t landed = 0;
	int32_t left = 0;
	int32_t entered = 0;
	int32_t exited = 0;
	float speed = 0.0f;

	for ( int32_t tick = 0; tick < 90; tick++ ) {

		physics::space_step ( world, SOLVER_STEP );

		for ( const physics::contact_event& seen : world.events ) {

			bool ground_pair = ( seen.a == ground && seen.b == one ) || ( seen.a == one && seen.b == ground );
			bool sensor_pair = ( seen.a == sensor && seen.b == one ) || ( seen.a == one && seen.b == sensor );

			if ( ground_pair && seen.begin ) {

				landed++;
				speed = landed == 1 ? seen.speed : speed;

			}

			if ( ground_pair && !seen.begin )
				left++;

			if ( sensor_pair && seen.sensor && seen.begin )
				entered++;

			if ( sensor_pair && seen.sensor && !seen.begin )
				exited++;

		}

	}

	stock::writer line;

	line.add ( "a bouncing ball reports touching the ground and leaving it, landed " ).number ( landed ).add ( " left " ).number ( left ).add ( " at " ).real ( speed );
	report.expect ( landed >= 1 && left >= 1 && speed > 6.0f, line.get ( ) );
	line.clear ( );
	line.add ( "and passing through a sensor reports entering and leaving it, entered " ).number ( entered ).add ( " exited " ).number ( exited );
	report.expect ( entered >= 1 && exited >= 1, line.get ( ) );
	report.expect ( world.bodies [ one ].place.position.y > 0.3f, "while the sensor never pushes the ball" );

}

void tests::solver_layers_filter_collisions ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::shape floor = physics_box ( 5.0f, 0.5f, 5.0f );
	physics::shape ghost = physics_sphere ( 0.5f );
	physics::shape solid = physics_sphere ( 0.5f );

	floor.layer = 2;
	ghost.layer = 1;
	settings.layers [ 1 ] = ~( 1u << 2 );
	physics::space_start ( world, settings );
	solver_add ( world, floor, physics_at ( 0.0f, -0.5f, 0.0f ), physics::body_kind::STATIC );

	int32_t through = solver_add ( world, ghost, physics_at ( 0.0f, 1.0f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t stopped = solver_add ( world, solid, physics_at ( 2.0f, 1.0f, 0.0f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 90 );
	report.expect ( world.bodies [ through ].place.position.y < -1.0f, "a ball on a layer that ignores the floor's layer falls through it" );
	report.expect ( physics_near ( world.bodies [ stopped ].place.position.y, 0.5f, 0.02f ), "and a ball on the default layer rests on it" );

}

void tests::solver_planar_bodies_stay_in_their_plane ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	int32_t boxes [ 6 ] = { };

	physics::space_start ( world, settings );
	solver_add ( world, physics_box ( 10.0f, 0.5f, 0.5f ), physics_turned ( 0.0f, -0.5f, 0.0f, { 0.0f, 0.0f, 1.0f }, 0.1f ), physics::body_kind::STATIC );

	for ( int32_t i = 0; i < 6; i++ ) {

		physics::body_definition made;

		made.position = { 0.3f * static_cast < float > ( i % 2 ), 1.0f + 1.1f * static_cast < float > ( i ), 0.0f };
		made.rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 0.3f * static_cast < float > ( i ) );
		made.collider = i % 2 == 0 ? physics_box ( 0.5f, 0.5f, 0.5f ) : physics_sphere ( 0.5f );
		made.locks = BODIES_PLANE;
		made.angular_velocity = { 3.0f, -2.0f, 1.0f };
		made.velocity = { 0.0f, 0.0f, 4.0f };
		boxes [ i ] = physics::space_add_body ( world, made );

	}

	solver_run ( world, 240 );

	bool flat = true;

	for ( int32_t b : boxes ) {

		const physics::body& one = world.bodies [ b ];

		flat = flat && one.place.position.z == 0.0f && one.place.rotation.x == 0.0f && one.place.rotation.y == 0.0f;

	}

	report.expect ( flat, "bodies locked to the plane never leave z = 0 and only turn about z, whatever they are given" );
	report.expect ( world.bodies [ boxes [ 0 ] ].place.position.y < 1.5f, "and still fall and pile up in the plane" );

}

void tests::solver_kinematic_platforms_carry_bodies ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::body_definition lift;

	physics::space_start ( world, settings );
	lift.kind = physics::body_kind::KINEMATIC;
	lift.collider = physics_box ( 2.0f, 0.2f, 2.0f );
	lift.velocity = { 1.0f, 0.0f, 0.0f };

	int32_t platform = physics::space_add_body ( world, lift );
	int32_t rider = solver_add ( world, physics_box ( 0.3f, 0.3f, 0.3f ), physics_at ( 0.0f, 0.5f, 0.0f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 120 );

	stock::writer line;

	line.add ( "a box on a platform moving at 1 m/s rides along with it, after two seconds at " ).real ( world.bodies [ rider ].place.position.x );
	report.expect ( physics_near ( world.bodies [ platform ].place.position.x, 2.0f, 1.0e-3f ), "a kinematic platform moves at its set speed whatever touches it" );
	report.expect ( world.bodies [ rider ].place.position.x > 1.8f && physics_near ( world.bodies [ rider ].place.position.y, 0.5f, 0.03f ), line.get ( ) );
	report.expect ( !world.bodies [ rider ].sleeping, "and never falls asleep while carried" );

}

void tests::solver_rays_answer_as_if_every_body_were_tried ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::query_filter all;
	stock::random_state dice = stock::random_seeded ( 21 );
	bool same = true;
	int32_t met = 0;
	int32_t shared = 0;

	physics::space_start ( world, settings );

	for ( int32_t i = 0; i < 400; i++ ) {

		physics::body_definition made;

		made.kind = physics::body_kind::STATIC;
		made.key = static_cast < uint64_t > ( ( i * 151 ) % 400 + 1 );
		made.position = { static_cast < float > ( stock::random_below ( dice, 12 ) ), static_cast < float > ( stock::random_below ( dice, 12 ) ), static_cast < float > ( stock::random_below ( dice, 12 ) ) };
		made.collider = i % 4 == 0 ? physics_sphere ( 0.5f ) : i % 4 == 1 ? physics_capsule ( 0.3f, 0.4f ) : physics_box ( 0.5f, 0.5f, 0.5f );
		physics::space_add_body ( world, made );

	}

	for ( int32_t i = 0; i < 2000; i++ ) {

		stock::vector3 from = { static_cast < float > ( stock::random_below ( dice, 33 ) ) * 0.5f - 2.0f, static_cast < float > ( stock::random_below ( dice, 33 ) ) * 0.5f - 2.0f, -3.0f };
		stock::vector3 to = from + stock::vector3 { 0.0f, 0.0f, i % 3 == 0 ? 0.005f : 20.0f };
		physics::query_hit found;
		physics::query_hit wanted;
		int32_t equal = 0;

		if ( i % 2 == 0 )
			to = { stock::random_between ( dice, -2.0f, 14.0f ), stock::random_between ( dice, -2.0f, 14.0f ), stock::random_between ( dice, -2.0f, 14.0f ) };

		if ( i % 5 == 0 )
			stock::swap ( from, to );

		for ( int32_t b = 0; b < world.bodies.count ( ); b++ ) {

			const physics::body& one = world.bodies [ b ];
			physics::ray_hit hit;

			if ( !physics::casting_ray ( one.collider, nullptr, one.place, from, to - from, hit ) )
				continue;

			equal = wanted.hit && hit.fraction == wanted.fraction ? equal + 1 : !wanted.hit || hit.fraction < wanted.fraction ? 0 : equal;
			physics::queries_take ( wanted, one, b, one.collider, hit.fraction, hit.point, hit.normal );

		}

		physics::queries_ray ( world, from, to, all, found );
		same = same && found.hit == wanted.hit && found.body == wanted.body && stock::bytes_equal ( &found.fraction, &wanted.fraction, sizeof ( float ) ) && found.point == wanted.point && found.normal == wanted.normal;
		met += wanted.hit ? 1 : 0;
		shared += equal > 0 ? 1 : 0;

	}

	report.expect ( same, "a ray gives the same body, distance, point and normal to the bit as trying every body in turn" );
	report.expect ( met > 500 && met < 2000 && shared > 50, "over rays that meet something, meet nothing, and meet two bodies at one distance" );

}

void tests::solver_queries_respect_layers_and_sensors ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::shape near = physics_box ( 0.5f, 0.5f, 0.5f );
	physics::shape far = physics_sphere ( 0.5f );
	physics::shape gate = physics_box ( 0.5f, 0.5f, 0.5f );
	physics::query_filter all;
	physics::query_filter only_far;
	physics::query_filter with_sensors;
	physics::query_hit hit;
	stock::list < int32_t > found;

	near.layer = 3;
	far.layer = 4;
	gate.sensor = true;
	only_far.layers = 1u << 4;
	with_sensors.sensors = true;
	physics::space_start ( world, settings );

	int32_t first = solver_add ( world, near, physics_at ( 5.0f, 0.0f, 0.0f ), physics::body_kind::STATIC );
	int32_t second = solver_add ( world, far, physics_at ( 10.0f, 0.0f, 0.0f ), physics::body_kind::STATIC );
	int32_t sensor = solver_add ( world, gate, physics_at ( 2.0f, 0.0f, 0.0f ), physics::body_kind::STATIC );

	report.expect ( physics::queries_ray ( world, { 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, all, hit ) && hit.body == first && physics_near ( hit.fraction, 4.5f / 20.0f, 1.0e-5f ), "a ray stops at the nearest solid body and skips sensors" );
	report.expect ( physics::queries_ray ( world, { 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, only_far, hit ) && hit.body == second && physics_near ( hit.point.x, 9.5f, 1.0e-4f ), "a ray limited to one layer passes the others" );
	report.expect ( physics::queries_ray ( world, { 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, with_sensors, hit ) && hit.body == sensor, "and a ray that asks for sensors meets them" );
	report.expect ( !physics::queries_ray ( world, { 0.0f, 3.0f, 0.0f }, { 20.0f, 3.0f, 0.0f }, all, hit ), "a ray over everything hits nothing" );
	report.expect ( physics::queries_cast ( world, physics_sphere ( 0.25f ), nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), { 20.0f, 0.0f, 0.0f }, all, hit ) && hit.body == first && physics_near ( hit.fraction, 4.25f / 20.0f, 2.0e-3f ), "a ball cast along the line stops at the first solid body" );
	report.same ( physics::queries_overlap ( world, physics_sphere ( 6.0f ), nullptr, physics_at ( 5.0f, 0.0f, 0.0f ), all, found ), 2, "a big ball overlaps both solid bodies" );
	report.same ( physics::queries_overlap ( world, physics_sphere ( 6.0f ), nullptr, physics_at ( 5.0f, 0.0f, 0.0f ), with_sensors, found ), 3, "and the sensor when asked" );
	report.expect ( found.count ( ) == 3 && found [ 0 ] == first && found [ 1 ] == second && found [ 2 ] == sensor, "listed in the order they were made" );
	report.expect ( physics::queries_closest ( world, { 7.0f, 0.0f, 0.0f }, 5.0f, all, hit ) && hit.body == first && physics_near ( hit.point, { 5.5f, 0.0f, 0.0f }, 1.0e-4f ) && physics_near ( hit.fraction, 1.5f, 1.0e-4f ), "the closest point is on the nearest body's surface" );
	report.expect ( physics::queries_closest ( world, { 7.0f, 0.0f, 0.0f }, 5.0f, only_far, hit ) && hit.body == second && physics_near ( hit.fraction, 2.5f, 1.0e-4f ), "and respects the layers asked for" );

}

void tests::solver_same_scene_gives_same_bits ( check& report ) {

	physics::space first;
	physics::space second;

	solver_scene ( first );
	solver_scene ( second );

	uint64_t middle = 0;

	for ( int32_t tick = 0; tick < 1000; tick++ ) {

		physics::space_step ( first, SOLVER_STEP );

		if ( tick == 499 )
			middle = physics::space_hash ( first );

	}

	solver_run ( second, 500 );

	bool halfway = physics::space_hash ( second ) == middle;

	solver_run ( second, 500 );

	uint64_t hash = physics::space_hash ( first );
	stock::writer line;

	report.expect ( halfway && hash == physics::space_hash ( second ), "the same scene stepped a thousand ticks twice ends in the same bits" );
	line.add ( "and in the bits this test fixes for every system and build, got 0x" ).hex ( hash, 16 );
	report.expect ( hash == SOLVER_SCENE_HASH, line.get ( ) );

}

void tests::solver_saved_contacts_resume_the_same_step ( check& report ) {

	physics::space first;
	physics::space second;
	stock::list < uint8_t > saved;

	solver_scene ( first );
	solver_scene ( second );
	solver_run ( first, 300 );

	for ( int32_t i = 0; i < first.bodies.count ( ); i++ ) {

		physics::body& from = first.bodies [ i ];
		physics::body& to = second.bodies [ i ];

		to.place = from.place;
		to.center = from.center;
		to.velocity = from.velocity;
		to.angular_velocity = from.angular_velocity;
		to.sleeping = from.sleeping;
		to.sleep_time = from.sleep_time;
		physics::space_measure_box ( second, to );
		physics::space_place_box ( second, i );

	}

	for ( int32_t j = 0; j < first.joints.count ( ); j++ )
		second.joints [ j ] = first.joints [ j ];

	physics::space_save_contacts ( first, saved );
	report.expect ( physics::space_load_contacts ( second, saved.data ( ), saved.count ( ) ), "saved contacts load back" );
	report.same ( second.contacts.count ( ), first.contacts.count ( ), "every contact comes back" );
	second.steps = first.steps;
	report.expect ( physics::space_hash ( first ) == physics::space_hash ( second ), "a space rebuilt from its bodies and saved contacts matches the original" );
	solver_run ( first, 300 );
	solver_run ( second, 300 );
	report.expect ( physics::space_hash ( first ) == physics::space_hash ( second ), "and steps on to the same bits" );
	report.expect ( !physics::space_load_contacts ( second, saved.data ( ), saved.count ( ) - 1 ), "a damaged contact record is refused" );

}

void tests::solver_crowd ( physics::space& in ) {

	solver_scene ( in );

	int32_t before = solver_add ( in, physics_box ( 5.0f, 0.2f, 5.0f ), physics_at ( -14.0f, 1.0f, -12.0f ), physics::body_kind::DYNAMIC );

	for ( int32_t i = 0; i < 100; i++ )
		solver_add ( in, physics_sphere ( 0.4f ), physics_at ( static_cast < float > ( i % 10 ) - 18.5f, 1.7f, static_cast < float > ( i / 10 ) - 16.5f ), physics::body_kind::DYNAMIC );

	for ( int32_t i = 0; i < 300; i++ )
		solver_add ( in, physics_box ( 0.4f, 0.4f, 0.4f ), physics_turned ( static_cast < float > ( i % 6 ), 1.0f + 0.9f * static_cast < float > ( i / 36 ), 12.0f + static_cast < float > ( ( i / 6 ) % 6 ), { 0.2f, 1.0f, 0.1f }, 0.05f * static_cast < float > ( i % 11 ) ), physics::body_kind::DYNAMIC );

	for ( int32_t i = 0; i < 40; i++ ) {

		physics::joint_definition link;

		link.kind = physics::joint_kind::BALL;
		link.a = before;
		link.b = solver_add ( in, physics_capsule ( 0.1f, 0.2f ), physics_turned ( 0.6f * static_cast < float > ( i ) - 8.6f, 1.0f, -12.0f, { 0.0f, 0.0f, 1.0f }, 0.5f * stock::pi_float ), physics::body_kind::DYNAMIC );
		link.anchor = { 0.6f * static_cast < float > ( i ) - 8.9f, 1.0f, -12.0f };
		physics::space_add_joint ( in, link );
		before = link.b;

	}

}

void tests::solver_any_number_of_workers_gives_the_same_bits ( check& report ) {

	const int32_t sizes [ 4 ] = { 0, 1, 3, 8 };
	uint64_t hashes [ 4 ] = { };
	stock::writer line;

	for ( int32_t s = 0; s < 4; s++ ) {

		physics::space world;
		jobs::pool workers;

		solver_crowd ( world );

		if ( sizes [ s ] > 0 )
			workers.start ( sizes [ s ] );

		for ( int32_t tick = 0; tick < 240; tick++ )
			physics::space_step ( world, SOLVER_STEP, &workers );

		workers.stop ( );
		hashes [ s ] = physics::space_hash ( world );

	}

	line.add ( "a pile, a loaded plate, a chain and every shape, stepped with no pool and with pools of 1, 3 and 8, end in one hash:" );

	for ( uint64_t hash : hashes )
		line.add ( " 0x" ).hex ( hash, 16 );

	report.expect ( hashes [ 0 ] == hashes [ 1 ] && hashes [ 0 ] == hashes [ 2 ] && hashes [ 0 ] == hashes [ 3 ], line.get ( ) );

}

void tests::solver_groups_never_share_a_moving_body ( check& report ) {

	physics::space world;
	stock::list < int32_t > seen;
	int32_t most = 0;
	int32_t shared = 0;
	int32_t grouped = 0;
	int32_t sunk = 0;

	solver_crowd ( world );

	for ( int32_t tick = 0; tick < 240; tick++ ) {

		physics::space_step ( world, SOLVER_STEP );

		const physics::coloring& colors = world.room.contact_colors;

		most = stock::max ( most, physics::colors_count ( colors ) );

		for ( int32_t c = 0; c < physics::colors_count ( colors ) && c < COLORS_MOST; c++ ) {

			seen.fill ( world.bodies.count ( ), 0 );

			for ( int32_t i = colors.starts [ c ]; i < colors.starts [ c + 1 ]; i++ ) {

				const physics::contact& touch = world.contacts [ world.room.pushing [ colors.order [ i ] ] ];
				const int32_t pushed [ 2 ] = { touch.a, touch.b };

				for ( int32_t one : pushed )
					if ( world.bodies [ one ].kind == physics::body_kind::DYNAMIC && world.bodies [ one ].motion != BODIES_FIXED && seen [ one ]++ > 0 )
						shared++;

				grouped++;

			}

		}

	}

	for ( const physics::body& one : world.bodies )
		if ( one.alive && one.has_shape && one.kind == physics::body_kind::DYNAMIC && one.place.position.y < 0.05f )
			sunk++;

	report.expect ( most > COLORS_MOST, "a plate under 100 balls has more contacts at once than there are groups" );
	report.expect ( grouped > 1000 && shared == 0, "no two contacts of one group push the same moving body" );
	report.same ( sunk, 0, "and nothing sinks into the ground" );

}

void tests::solver_steady_ticks_take_no_memory ( check& report ) {

	physics::space world;
	physics::space_settings settings;

	settings.sleeping = false;
	physics::space_start ( world, settings );
	solver_ground ( world );

	for ( int32_t i = 0; i < 200; i++ )
		solver_add ( world, physics_box ( 0.5f, 0.5f, 0.5f ), physics_at ( 1.05f * static_cast < float > ( i % 8 ), 0.5f + 1.01f * static_cast < float > ( i / 64 ), 1.05f * static_cast < float > ( ( i / 8 ) % 8 ) ), physics::body_kind::DYNAMIC );

	solver_run ( world, 120 );

	int64_t before = stock::memory_cache_taken ( );

	solver_run ( world, 60 );
	report.same ( static_cast < int32_t > ( stock::memory_cache_taken ( ) - before ), 0, "sixty ticks of 200 boxes at rest, kept awake, ask for no memory" );

}

void tests::solver_thousand_boxes_fall_within_budget ( check& report ) {

	physics::space world;
	physics::space_settings settings;

	physics::space_start ( world, settings );
	solver_add ( world, physics_box ( 50.0f, 0.5f, 50.0f ), physics_at ( 0.0f, -0.5f, 0.0f ), physics::body_kind::STATIC );

	for ( int32_t i = 0; i < 1000; i++ ) {

		float x = static_cast < float > ( i % 10 ) * 1.5f - 6.75f;
		float y = 0.6f + static_cast < float > ( ( i / 10 ) % 10 ) * 1.5f;
		float z = static_cast < float > ( i / 100 ) * 1.5f - 6.75f;

		solver_add ( world, physics_box ( 0.5f, 0.5f, 0.5f ), physics_turned ( x, y, z, { 0.3f, 1.0f, 0.2f }, 0.01f * static_cast < float > ( i % 17 ) ), physics::body_kind::DYNAMIC );

	}

	int64_t total = 0;
	int64_t slowest = 0;
	int32_t ticks = 240;
	int64_t phases [ 4 ] = { };
	stock::list < int64_t > times;

	for ( int32_t tick = 0; tick < ticks; tick++ ) {

		int64_t began = os::clock_now ( );

		world.events.clear ( );
		physics::space_prepare ( world );
		physics::touching_find_pairs ( world, nullptr );

		int64_t paired = os::clock_now ( );

		phases [ 3 ] += world.room.pairs.count ( );
		physics::touching_collide ( world, nullptr );

		int64_t collided = os::clock_now ( );

		physics::space_islands ( world, 1.0f / 60.0f );
		physics::solving_run ( world, SOLVER_STEP, nullptr );

		int64_t solved = os::clock_now ( );

		physics::space_sleep ( world );
		world.steps++;

		int64_t taken = os::clock_now ( ) - began;

		phases [ 0 ] += paired - began;
		phases [ 1 ] += collided - paired;
		phases [ 2 ] += solved - collided;
		total += taken;
		slowest = stock::max ( slowest, taken );
		times.push ( taken );

	}

	stock::sort_stable ( times, [ ] ( int64_t a, int64_t b ) {

		return a < b;

	} );

	double average = static_cast < double > ( total ) / static_cast < double > ( ticks ) / 1.0e6;
	double middle = static_cast < double > ( times [ ticks / 2 ] ) / 1.0e6;
	double worst = static_cast < double > ( slowest ) / 1.0e6;
	int32_t standing = 0;

	for ( const physics::body& one : world.bodies )
		if ( one.alive && one.kind == physics::body_kind::DYNAMIC && one.place.position.y > 0.3f )
			standing++;

#if defined ( LATHE_CHECKS )
	double budget = 40.0;
#else
	double budget = 8.0;
#endif

	stock::writer line;

	line.add ( "1000 boxes falling onto a plane and piling up step in under " ).fixed ( budget, 0 ).add ( " ms a tick, the median tick took " ).fixed ( middle, 2 ).add ( " ms, " ).fixed ( average, 2 ).add ( " ms on average and " ).fixed ( worst, 2 ).add ( " ms at worst; pairs " ).fixed ( static_cast < double > ( phases [ 0 ] ) / ticks / 1.0e6, 2 ).add ( " ms, contacts " ).fixed ( static_cast < double > ( phases [ 1 ] ) / ticks / 1.0e6, 2 ).add ( " ms, solver " ).fixed ( static_cast < double > ( phases [ 2 ] ) / ticks / 1.0e6, 2 ).add ( " ms, " ).number ( world.contacts.count ( ) ).add ( " contacts, " ).number ( phases [ 3 ] / ticks ).add ( " pairs a tick" );

	physics::collide_room room;
	physics::manifold found;
	int64_t bench = os::clock_now ( );

	physics::shape crate = physics_box ( 0.5f, 0.5f, 0.5f );
	physics::pose below = physics_at ( 0.0f, 0.0f, 0.0f );
	physics::pose above = physics_turned ( 0.01f, 0.99f, 0.0f, { 0.0f, 1.0f, 0.0f }, 0.1f );

	for ( int32_t i = 0; i < 20000; i++ )
		physics::manifolds_collide ( crate, nullptr, below, crate, nullptr, above, 0.02f, room, found );

	line.add ( "; one box pair takes " ).fixed ( static_cast < double > ( os::clock_now ( ) - bench ) / 20000.0, 0 ).add ( " ns" );

	stock::writer note;

	note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( middle < budget, line.get ( ) );
	report.same ( standing, 1000, "and every box stays above the plane" );

}

void tests::solver_tests ( suite& into ) {

	into.add ( "solver_a_falling_ball_follows_gravity", solver_a_falling_ball_follows_gravity );
	into.add ( "solver_a_box_stack_settles_and_sleeps", solver_a_box_stack_settles_and_sleeps );
	into.add ( "solver_a_tall_stack_does_not_lean", solver_a_tall_stack_does_not_lean );
	into.add ( "solver_bounces_follow_restitution", solver_bounces_follow_restitution );
	into.add ( "solver_friction_holds_and_slides_by_coulomb", solver_friction_holds_and_slides_by_coulomb );
	into.add ( "solver_friction_is_whole_on_bodies_held_to_a_plane", solver_friction_is_whole_on_bodies_held_to_a_plane );
	into.add ( "solver_ball_and_distance_joints_keep_their_length", solver_ball_and_distance_joints_keep_their_length );
	into.add ( "solver_hinges_stop_at_limits_and_turn_with_motors", solver_hinges_stop_at_limits_and_turn_with_motors );
	into.add ( "solver_sliders_and_fixed_joints_hold", solver_sliders_and_fixed_joints_hold );
	into.add ( "solver_springs_swing_at_their_frequency", solver_springs_swing_at_their_frequency );
	into.add ( "solver_islands_wake_when_touched", solver_islands_wake_when_touched );
	into.add ( "solver_rests_until_something_changes", solver_rests_until_something_changes );
	into.add ( "solver_sensors_see_what_already_sleeps", solver_sensors_see_what_already_sleeps );
	into.add ( "solver_pairs_are_whole_whatever_changes", solver_pairs_are_whole_whatever_changes );
	into.add ( "solver_kept_pairs_change_no_bits", solver_kept_pairs_change_no_bits );
	into.add ( "solver_sleepers_give_way_the_tick_they_are_struck", solver_sleepers_give_way_the_tick_they_are_struck );
	into.add ( "solver_events_report_begin_and_end", solver_events_report_begin_and_end );
	into.add ( "solver_layers_filter_collisions", solver_layers_filter_collisions );
	into.add ( "solver_planar_bodies_stay_in_their_plane", solver_planar_bodies_stay_in_their_plane );
	into.add ( "solver_kinematic_platforms_carry_bodies", solver_kinematic_platforms_carry_bodies );
	into.add ( "solver_queries_respect_layers_and_sensors", solver_queries_respect_layers_and_sensors );
	into.add ( "solver_rays_answer_as_if_every_body_were_tried", solver_rays_answer_as_if_every_body_were_tried );
	into.add ( "solver_same_scene_gives_same_bits", solver_same_scene_gives_same_bits );
	into.add ( "solver_saved_contacts_resume_the_same_step", solver_saved_contacts_resume_the_same_step );
	into.add ( "solver_any_number_of_workers_gives_the_same_bits", solver_any_number_of_workers_gives_the_same_bits );
	into.add ( "solver_groups_never_share_a_moving_body", solver_groups_never_share_a_moving_body );
	into.add ( "solver_steady_ticks_take_no_memory", solver_steady_ticks_take_no_memory );
	into.add ( "solver_thousand_boxes_fall_within_budget", solver_thousand_boxes_fall_within_budget );

}