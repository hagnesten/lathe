#include "tests/serving_tests/serving_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/jointing_tests/jointing_tests.h"
#include "play/bodies/bodies.h"
#include "play/joint_lines/joint_lines.h"
#include "workshop/actions/actions.h"
#include "world/scenes/scenes.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

lathe::servo tests::serving_of ( const world::world& game, world::entity one ) {

	lathe::servo read;

	stock::bytes_copy ( &read, world::world_read ( game, one, game.types.servo ), sizeof ( read ) );

	return read;

}

lathe::servo_reach tests::serving_left ( const world::world& game, world::entity one ) {

	lathe::servo_reach read;

	stock::bytes_copy ( &read, world::world_read ( game, one, game.types.servo_reach ), sizeof ( read ) );

	return read;

}

world::entity tests::serving_bar ( world::world& game, int32_t at, world::entity to, lathe::vector3 axis, const lathe::servo& servo ) {

	world::entity bar = bodies_solid ( game, 0.5 + at, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	lathe::joint_3d hinge;

	bodies_size ( game, bar, 1.0f, 0.2f, 0.2f );
	hinge.kind = lathe::JOINT_HINGE;
	hinge.to = to.valid ( ) ? jointing_name ( to ) : lathe::entity ( );
	hinge.anchor = { -0.5f, 0.0f, 0.0f };
	hinge.axis = axis;
	jointing_add ( game, bar, hinge );
	stock::bytes_copy ( world::world_add ( game, bar, game.types.servo ), &servo, sizeof ( servo ) );

	return bar;

}

world::entity tests::serving_crane ( world::world& game, stock::list < world::entity >& bars ) {

	bars.clear ( );

	for ( int32_t i = 0; i < 5; i++ )
		bars.push ( serving_bar ( game, i, i == 0 ? world::entity ( ) : bars [ i - 1 ], i == 0 ? lathe::vector3 { 0.0f, 1.0f, 0.0f } : lathe::vector3 { 0.0f, 0.0f, 1.0f }, lathe::servo ( ) ) );

	return bars.back ( );

}

void tests::serving_sends ( world::world& game, world::entity hand, const lathe::servo_reach& what ) {

	lathe::servo_reach made = what;

	made.tip = { 0.5f, 0.0f, 0.0f };
	stock::bytes_copy ( world::world_add ( game, hand, game.types.servo_reach ), &made, sizeof ( made ) );

}

stock::vector3d tests::serving_tip ( const world::world& game, world::entity hand ) {

	stock::quaternion turned;

	stock::bytes_copy ( &turned, world::world_read ( game, hand, game.types.rotation ), 16 );

	return stock::offset ( bodies_where ( game, hand ), stock::rotate ( turned, { 0.5f, 0.0f, 0.0f } ) );

}

void tests::serving_servos_go_where_they_are_told ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	lathe::servo servo;

	bodies_bench_start ( bench );
	servo.target = 60.0f;
	servo.speed = 90.0f;
	servo.hertz = 8.0f;

	world::entity bar = serving_bar ( game, 0, world::entity ( ), { 0.0f, 0.0f, 1.0f }, servo );

	bodies_run ( bench, 20 );
	report.close ( serving_of ( game, bar ).goal, 30.0, 1.0e-3, "at 90 degrees a second a servo's goal has moved 30 degrees in a third of a second" );
	bodies_run ( bench, 100 );
	report.close ( jointing_read ( game, bar ).moved, 60.0, 0.05, "and holds its bar at 60 against gravity" );
	report.close ( jointing_read ( game, bar ).torque, 9.81 * 0.5 * 0.5, 0.01, "with the torque of its weight, m g times half a meter times the cosine" );

	servo = serving_of ( game, bar );
	servo.lift = false;
	servo.hertz = 2.0f;
	stock::bytes_copy ( world::world_write ( game, bar, game.types.servo ), &servo, sizeof ( servo ) );
	bodies_run ( bench, 240 );

	double inertia = 1.0 / 3.0 + 0.04 / 12.0;
	double stiff = 4.0 * 3.14159265358979 * 4.0 * 3.14159265358979 * inertia;
	double sag = stock::radians ( 60.0f - jointing_read ( game, bar ).moved );

	report.close ( sag * stiff, 9.81 * 0.5 * stock::cos ( stock::radians ( jointing_read ( game, bar ).moved ) ), 0.02, "without lift it sags until its spring, the inertia times the square of its angular rate, carries the weight" );

}

void tests::serving_servos_give_way_at_their_strength ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	lathe::servo servo;

	bodies_bench_start ( bench );
	servo.strength = 2.4525f;

	world::entity bar = serving_bar ( game, 0, world::entity ( ), { 0.0f, 0.0f, 1.0f }, servo );

	lathe::rigid_body_3d body;

	stock::bytes_copy ( &body, world::world_read ( game, bar, game.types.rigid_body_3d ), sizeof ( body ) );
	body.angular_damping = 2.0f;
	stock::bytes_copy ( world::world_write ( game, bar, game.types.rigid_body_3d ), &body, sizeof ( body ) );
	bodies_run ( bench, 1200 );
	report.close ( jointing_read ( game, bar ).moved, -60.0, 1.0, "a servo with half the torque its bar needs lets it down to where the weight pulls half as hard, 60 degrees under level" );

}

void tests::serving_arms_reach_their_goal ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	stock::list < world::entity > bars;
	lathe::servo_reach reach;

	bodies_bench_start ( bench );

	world::entity hand = serving_crane ( game, bars );
	world::entity mark = world::world_create ( game );
	const double places [ 3 ] [ 3 ] = { { 2.0, 3.0, 1.0 }, { 3.0, 0.0, 0.0 }, { -1.0, 2.5, -2.0 } };
	const char* told [ 3 ] = { "five bars reach an entity up and to the side", "a place straight back along the arm", "and one behind them" };

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( i == 0 ) {

			stock::bytes_copy ( world::world_add ( game, mark, game.types.position ), places [ 0 ], 24 );
			reach.to = jointing_name ( mark );
			serving_sends ( game, hand, reach );

		} else
			stock::bytes_copy ( world::world_write ( game, mark, game.types.position ), places [ i ], 24 );

		bodies_run ( bench, 240 );

		stock::vector3d at = serving_tip ( game, hand );

		report.close ( stock::length ( stock::vector3 { static_cast < float > ( at.x - places [ i ] [ 0 ] ), static_cast < float > ( at.y - places [ i ] [ 1 ] ), static_cast < float > ( at.z - places [ i ] [ 2 ] ) } ), 0.0, 0.002, told [ i ] );
		report.close ( serving_left ( game, hand ).left, 0.0, 0.002, "and know they are there" );

	}

	const double away [ 3 ] = { 0.0, 8.0, 0.0 };

	stock::bytes_copy ( world::world_write ( game, mark, game.types.position ), away, 24 );
	bodies_run ( bench, 480 );
	report.close ( serving_left ( game, hand ).left, 4.0623, 0.01, "they stretch out toward one they cannot reach: four bars on the end of a level one, sqrt ( 65 ) - 4 meters short" );

}

void tests::serving_arms_keep_to_their_limits ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	stock::list < world::entity > bars;
	lathe::servo_reach reach;
	float widest = 0.0f;

	bodies_bench_start ( bench );

	world::entity hand = serving_crane ( game, bars );

	for ( world::entity bar : bars ) {

		lathe::joint_3d hinge = jointing_read ( game, bar );

		hinge.limited = true;
		hinge.lower = -40.0f;
		hinge.upper = 40.0f;
		stock::bytes_copy ( world::world_write ( game, bar, game.types.joint_3d ), &hinge, sizeof ( hinge ) );

	}

	reach.goal = { 2.5f, 3.0f, 0.5f };
	serving_sends ( game, hand, reach );

	for ( int32_t i = 0; i < 300; i++ ) {

		bodies_run ( bench, 1 );

		for ( world::entity bar : bars )
			widest = stock::max ( widest, stock::abs ( jointing_read ( game, bar ).moved ) );

	}

	report.close ( serving_left ( game, hand ).left, 0.0, 0.002, "an arm whose hinges turn 40 degrees each way still finds a way there" );
	report.close ( widest, 40.0, 0.1, "and no hinge goes past its limit" );

}

void tests::serving_hands_turn_with_what_they_reach_for ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	const lathe::vector3 axes [ 6 ] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f } };
	stock::quaternion wanted = stock::axis_angle ( stock::normalize ( stock::vector3 { 1.0f, 2.0f, 0.5f } ), 0.9f );
	const double place [ 3 ] = { 2.0, 2.0, 1.0 };
	lathe::servo_reach reach;
	world::entity hand;

	bodies_bench_start ( bench );

	for ( int32_t i = 0; i < 6; i++ )
		hand = serving_bar ( game, i, hand, axes [ i ], lathe::servo ( ) );

	world::entity mark = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, mark, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, mark, game.types.rotation ), &wanted, 16 );
	reach.to = jointing_name ( mark );
	reach.turns = true;
	serving_sends ( game, hand, reach );
	bodies_run ( bench, 480 );

	stock::quaternion turned;
	stock::vector3 axis;
	float angle = 0.0f;

	stock::bytes_copy ( &turned, world::world_read ( game, hand, game.types.rotation ), 16 );
	stock::to_axis_angle ( turned * stock::conjugate ( wanted ), axis, angle );
	report.close ( serving_left ( game, hand ).left, 0.0, 0.002, "six hinges bring a hand to a place" );
	report.close ( stock::min ( angle, 2.0f * stock::pi_float - angle ), 0.0, 0.002, "turned as the entity there is" );

}

void tests::serving_flat_arms_reach ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	world::entity hand;
	lathe::servo servo;
	lathe::servo_reach reach;

	bodies_bench_start ( bench );

	for ( int32_t i = 0; i < 3; i++ ) {

		world::entity bar = bodies_flat ( game, 0.5 + 1.2 * i, 0.0, lathe::COLLIDER_2D_BOX, true );
		lathe::joint_2d pin;

		pin.kind = i == 2 ? lathe::JOINT_2D_SLIDER : lathe::JOINT_2D_PIN;
		pin.axis = { 1.0f, 0.0f };
		pin.anchor = { -0.6f, 0.0f };
		pin.to = i == 0 ? lathe::entity ( ) : jointing_name ( hand );
		stock::bytes_copy ( world::world_add ( game, bar, game.types.joint_2d ), &pin, sizeof ( pin ) );
		stock::bytes_copy ( world::world_add ( game, bar, game.types.servo ), &servo, sizeof ( servo ) );
		hand = bar;

	}

	reach.goal = { 1.5f, 2.0f, 0.0f };
	stock::bytes_copy ( world::world_add ( game, hand, game.types.servo_reach ), &reach, sizeof ( reach ) );
	bodies_run ( bench, 300 );
	report.close ( serving_left ( game, hand ).left, 0.0, 0.002, "a flat arm knows it is there" );

	double at [ 2 ] = { };

	stock::bytes_copy ( at, world::world_read ( game, hand, game.types.position_2d ), 16 );
	report.close ( at [ 0 ], 1.5, 0.002, "two pins and a slider in the plane have brought its last part across" );
	report.close ( at [ 1 ], 2.0, 0.002, "and up to its goal" );

}

void tests::serving_action_makes_an_arm_that_reaches ( check& report ) {

	for ( int32_t i = 0; i < 2; i++ ) {

		bool flat = i == 1;
		journal_bench bench;
		workshop::action_registry registry;
		workshop::action_context at;
		world::schedule plan;
		stock::list < stock::vector3d > lines;

		journal_bench_start ( bench );
		workshop::actions_builtin ( registry );
		at.doc = &bench.doc;

		int32_t steps = bench.doc.at;
		workshop::action_result made = workshop::actions_command ( registry, at, flat ? "arm_add joints=3 flat=true" : "arm_add" );

		if ( !report.expect ( made.fine, made.message.get ( ) ) )
			return;

		world::entity hand = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );

		report.expect ( bench.doc.at == steps + 1, "an arm is made in one step" );
		play::bodies_add ( plan, &bench.game.types );

		for ( int32_t tick = 0; tick < 300; tick++ )
			world::schedule_tick ( plan, bench.game, nullptr );

		report.close ( serving_left ( bench.game, hand ).left, 0.0, 0.002, "and reaches its ball when it plays" );
		play::joint_lines ( bench.game, hand, flat, lines );

		int32_t drawn = lines.count ( );

		world::world_remove ( bench.game, hand, bench.game.types.servo );
		play::joint_lines ( bench.game, hand, flat, lines );
		report.same ( drawn - lines.count ( ), 2, "a servo is drawn as a hand at its target" );
		drawn = lines.count ( );
		world::world_remove ( bench.game, hand, bench.game.types.servo_reach );
		play::joint_lines ( bench.game, hand, flat, lines );
		report.same ( drawn - lines.count ( ), 2 + 3 * 2 * BODIES_RING_STEPS, "and a reach as a line to a ball at its goal" );
		report.expect ( !workshop::actions_command ( registry, at, "arm_add joints=1" ).fine, "an arm has two joints or more" );

	}

}

void tests::serving_scene_ends_in_fixed_bits ( check& report ) {

	uint64_t hashes [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		bodies_bench bench;
		jobs::pool workers;
		world::snapshot mark;
		stock::list < world::entity > bars;
		lathe::servo_reach reach;

		bodies_bench_start ( bench );
		reach.goal = { 1.0f, 3.0f, 2.0f };
		serving_sends ( bench.game, serving_crane ( bench.game, bars ), reach );
		workers.start ( i == 0 ? 1 : 6 );
		bench.plan.workers = &workers;
		bodies_run ( bench, 60 );
		world::snapshot_take ( bench.game, mark );
		bodies_run ( bench, 120 );
		hashes [ i ] = jointing_hash ( bench.game );
		world::snapshot_restore ( bench.game, mark );
		bodies_run ( bench, 120 );
		workers.stop ( );
		report.expect ( jointing_hash ( bench.game ) == hashes [ i ], "going back 120 ticks and running them again gives the same bits" );

	}

	report.expect ( hashes [ 0 ] == hashes [ 1 ], "one worker and six give the same state" );
	report.expect ( hashes [ 0 ] == SERVING_SCENE_HASH, stock::writer ( ).add ( "and so does every system and build, " ).hex ( hashes [ 0 ], 16 ).get ( ) );

}

void tests::serving_tests ( suite& into ) {

	into.add ( "serving_servos_go_where_they_are_told", serving_servos_go_where_they_are_told );
	into.add ( "serving_servos_give_way_at_their_strength", serving_servos_give_way_at_their_strength );
	into.add ( "serving_arms_reach_their_goal", serving_arms_reach_their_goal );
	into.add ( "serving_arms_keep_to_their_limits", serving_arms_keep_to_their_limits );
	into.add ( "serving_hands_turn_with_what_they_reach_for", serving_hands_turn_with_what_they_reach_for );
	into.add ( "serving_flat_arms_reach", serving_flat_arms_reach );
	into.add ( "serving_action_makes_an_arm_that_reaches", serving_action_makes_an_arm_that_reaches );
	into.add ( "serving_scene_ends_in_fixed_bits", serving_scene_ends_in_fixed_bits );

}