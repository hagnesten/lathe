#include "tests/jointing_tests/jointing_tests.h"
#include "play/joint_lines/joint_lines.h"
#include "world/cells/cells.h"
#include "workshop/actions/actions.h"
#include "world/events/events.h"
#include "world/snapshots/snapshots.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

lathe::entity tests::jointing_name ( world::entity one ) {

	lathe::entity named;

	stock::bytes_copy ( &named, &one, 8 );

	return named;

}

world::entity tests::jointing_ball ( world::world& game, double x, double y, double z ) {

	return bodies_solid ( game, x, y, z, TYPES_COLLIDER_SPHERE, true );

}

world::entity tests::jointing_add ( world::world& game, world::entity on, const lathe::joint_3d& made ) {

	stock::bytes_copy ( world::world_add ( game, on, game.types.joint_3d ), &made, sizeof ( made ) );

	return on;

}

lathe::joint_3d tests::jointing_read ( const world::world& game, world::entity one ) {

	lathe::joint_3d read;

	stock::bytes_copy ( &read, world::world_read ( game, one, game.types.joint_3d ), sizeof ( read ) );

	return read;

}

void tests::jointing_ropes_hold_what_hangs_from_them ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	world::entity upper = jointing_ball ( game, 0.0, 4.0, 0.0 );
	world::entity lower = jointing_ball ( game, 0.0, 2.0, 0.0 );
	lathe::joint_3d rope;

	rope.kind = lathe::JOINT_DISTANCE;
	rope.far_end = { 0.0f, 5.0f, 0.0f };
	jointing_add ( game, upper, rope );
	rope.to = jointing_name ( upper );
	rope.far_end = lathe::vector3 ( );
	rope.limited = true;
	rope.upper = 3.0f;
	jointing_add ( game, lower, rope );
	bodies_run ( bench, 600 );

	stock::writer line;
	lathe::joint_3d held = jointing_read ( game, upper );
	lathe::joint_3d below = jointing_read ( game, lower );

	line.add ( "the upper rope carries two kilograms, 19.62 N, and the lower one, 9.81 N, carry " ).fixed ( held.force, 3 ).add ( " and " ).fixed ( below.force, 3 );
	report.expect ( stock::abs ( held.force - 19.62f ) < 0.02f && stock::abs ( below.force - 9.81f ) < 0.02f, line.get ( ) );
	report.close ( bodies_where ( game, upper ).y, 4.0, 0.002, "a distance joint keeps the length it was made with" );
	report.close ( bodies_where ( game, lower ).y, 1.0, 0.002, "a limited one lets go of nothing until its longest length" );
	report.close ( below.moved, 3.0, 0.002, "and tells how long it is" );

}

void tests::jointing_motors_turn_to_their_limits ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	world::entity door = bodies_solid ( game, 1.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity sled = bodies_solid ( game, 0.0, 0.0, 6.0, TYPES_COLLIDER_BOX, true );
	lathe::joint_3d hinge;
	lathe::joint_3d rail;

	hinge.kind = lathe::JOINT_HINGE;
	hinge.anchor = { -1.0f, 0.0f, 0.0f };
	hinge.motor = true;
	hinge.motor_speed = 90.0f;
	jointing_add ( game, door, hinge );
	rail.kind = lathe::JOINT_SLIDER;
	rail.axis = { 1.0f, 0.0f, 0.0f };
	rail.motor = true;
	rail.motor_speed = 0.5f;
	rail.limited = true;
	rail.upper = 0.75f;
	jointing_add ( game, sled, rail );
	bodies_run ( bench, 60 );
	report.close ( jointing_read ( game, door ).moved, 90.0, 1.0, "a hinge's motor at 90 degrees a second turns it a quarter in a second" );
	report.close ( bodies_where ( game, door ).z, -1.0, 0.03, "about its axis, by the right hand" );
	report.close ( jointing_read ( game, sled ).moved, 0.5, 0.01, "and a slider's motor at half a meter a second slides it half a meter" );
	bodies_run ( bench, 120 );
	report.close ( bodies_where ( game, sled ).x, 0.75, 0.005, "until its limit stops it" );

}

void tests::jointing_pulls_and_poses_reach_their_targets ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	world::entity ball = jointing_ball ( game, 0.0, 1.0, 0.0 );
	world::entity arm = bodies_solid ( game, 5.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	lathe::joint_3d pull;
	lathe::joint_3d cone;
	lathe::joint_pose_3d pose;
	stock::quaternion turn = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, stock::radians ( 20.0f ) );

	pull.kind = lathe::JOINT_PULL;
	pull.far_end = { 2.0f, 3.0f, 0.0f };
	pull.hertz = 2.0f;
	pull.damping = 1.0f;
	jointing_add ( game, ball, pull );
	cone.kind = lathe::JOINT_CONE;
	cone.swing = { 40.0f, 40.0f };
	jointing_add ( game, arm, cone );
	stock::bytes_copy ( &pose.target, &turn, 16 );
	stock::bytes_copy ( world::world_add ( game, arm, game.types.joint_pose_3d ), &pose, sizeof ( pose ) );
	bodies_run ( bench, 300 );

	stock::vector3d at = bodies_where ( game, ball );
	double stretch = 9.81 / ( ( 2.0 * stock::pi * 2.0 ) * ( 2.0 * stock::pi * 2.0 ) );
	stock::writer line;

	line.add ( "a pull at 2 hertz draws a ball to its far end and lets it sag g over the square of its angular rate, 62 mm, at " ).fixed ( at.x, 4 ).letter ( ' ' ).fixed ( at.y, 4 );
	report.expect ( stock::abs ( at.x - 2.0 ) < 0.001 && stock::abs ( at.y - ( 3.0 - stretch ) ) < 0.002, line.get ( ) );

	stock::quaternion turned;

	stock::bytes_copy ( &turned, world::world_read ( game, arm, game.types.rotation ), 16 );

	stock::vector3 up = stock::rotate ( turned, { 0.0f, 1.0f, 0.0f } );

	report.close ( stock::degrees ( stock::length ( stock::cross ( up, { 0.0f, 1.0f, 0.0f } ) ) ), stock::degrees ( stock::sin ( stock::radians ( 20.0f ) ) ), 0.2, "a pose holds a cone's arm 20 degrees over" );

}

void tests::jointing_gears_pass_a_motor_on ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	world::entity large = jointing_ball ( game, 0.0, 0.0, 0.0 );
	world::entity small = jointing_ball ( game, 3.0, 0.0, 0.0 );
	world::entity teeth = world::world_create ( game );
	lathe::joint_3d axle;
	lathe::joint_3d gear;

	axle.kind = lathe::JOINT_HINGE;
	jointing_add ( game, small, axle );
	axle.motor = true;
	axle.motor_speed = 60.0f;
	jointing_add ( game, large, axle );
	gear.kind = lathe::JOINT_GEAR;
	gear.body = jointing_name ( large );
	gear.to = jointing_name ( small );
	gear.teeth = { 20.0f, 10.0f };
	jointing_add ( game, teeth, gear );
	bodies_run ( bench, 60 );
	report.close ( jointing_read ( game, large ).moved, 60.0, 1.0, "an axle turns 60 degrees in a second" );
	report.close ( jointing_read ( game, small ).moved, -120.0, 1.0, "and one geared to it at half the teeth turns twice as far the other way" );

}

void tests::jointing_breaks_under_a_load_and_mends ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	world::entity strong = jointing_ball ( game, 0.0, 5.0, 0.0 );
	world::entity weak = jointing_ball ( game, 5.0, 5.0, 0.0 );
	lathe::joint_3d hold;

	hold.strength = 12.0f;
	jointing_add ( game, strong, hold );
	hold.strength = 8.0f;
	jointing_add ( game, weak, hold );

	int32_t told = 0;
	bool right = true;

	for ( int32_t tick = 0; tick < 60; tick++ ) {

		int32_t count = 0;

		bodies_run ( bench, 1 );

		const uint8_t* events = world::events_read ( game, game.types.joint_break, count );

		for ( int32_t e = 0; e < count; e++ ) {

			lathe::joint_break broke;

			stock::bytes_copy ( &broke, events + e * static_cast < int32_t > ( sizeof ( broke ) ), sizeof ( broke ) );
			right = right && broke.joint.index == weak.index && broke.force > 8.0f && broke.force < 11.0f;
			told++;

		}

	}

	report.expect ( !jointing_read ( game, strong ).broken && bodies_where ( game, strong ).y > 4.99, "a joint of 12 N holds a kilogram" );
	report.expect ( jointing_read ( game, weak ).broken && bodies_where ( game, weak ).y < 1.0, "one of 8 N breaks and lets it fall" );
	report.expect ( told == 1 && right, "and one event names it and the force that broke it" );

	lathe::joint_3d mended = jointing_read ( game, weak );

	mended.broken = false;
	mended.strength = 0.0f;
	stock::bytes_copy ( world::world_write ( game, weak, game.types.joint_3d ), &mended, sizeof ( mended ) );

	double from = bodies_where ( game, weak ).y;

	bodies_run ( bench, 120 );
	report.close ( bodies_where ( game, weak ).y, from, 0.05, "set to not broken it holds the ball where it is by then" );

}

void tests::jointing_wakes_what_it_joins ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	world::entity hung = jointing_ball ( game, 0.0, 5.0, 0.0 );
	world::entity door = bodies_solid ( game, 5.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	lathe::joint_3d hold;
	lathe::joint_3d hinge;

	auto asleep = [ & ] ( world::entity one ) {

		return world::world_read ( game, one, game.types.rigid_body_3d ) [ 49 ] != 0;

	};

	hold.kind = lathe::JOINT_FIXED;
	hinge.kind = lathe::JOINT_HINGE;
	jointing_add ( game, hung, hold );
	jointing_add ( game, door, hinge );
	bodies_run ( bench, 90 );
	report.expect ( asleep ( hung ) && asleep ( door ), "bodies held still by joints fall asleep" );

	int64_t before = stock::memory_cache_taken ( );

	bodies_run ( bench, 60 );
	report.same ( static_cast < int32_t > ( stock::memory_cache_taken ( ) - before ), 0, "and sixty more ticks of them ask for no memory" );
	hinge.motor = true;
	hinge.motor_speed = 90.0f;
	stock::bytes_copy ( world::world_write ( game, door, game.types.joint_3d ), &hinge, sizeof ( hinge ) );
	world::world_remove ( game, hung, game.types.joint_3d );
	bodies_run ( bench, 60 );
	report.close ( jointing_read ( game, door ).moved, 90.0, 1.0, "turning a motor on wakes the body it turns" );
	report.expect ( bodies_where ( game, hung ).y < 1.0, "and taking a joint off wakes the body it held" );

	world::entity base = jointing_ball ( game, 20.0, 5.0, 0.0 );
	world::entity rider = jointing_ball ( game, 22.0, 5.0, 0.0 );

	hold.to = jointing_name ( base );
	jointing_add ( game, rider, hold );
	bodies_run ( bench, 10 );
	world::world_destroy ( game, base );
	bodies_run ( bench, 10 );
	report.expect ( bodies_where ( game, rider ).y < 5.0, "a joint whose other body is gone holds nothing" );

}

void tests::jointing_flat_joints_turn_and_slide_in_their_plane ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	auto add = [ & ] ( world::entity on, const lathe::joint_2d& made ) {

		stock::bytes_copy ( world::world_add ( game, on, game.types.joint_2d ), &made, sizeof ( made ) );

	};

	auto read = [ & ] ( world::entity one ) {

		lathe::joint_2d now;

		stock::bytes_copy ( &now, world::world_read ( game, one, game.types.joint_2d ), sizeof ( now ) );

		return now;

	};

	world::entity wheel = bodies_flat ( game, 0.0, 0.0, lathe::COLLIDER_2D_CIRCLE, true );
	world::entity lift = bodies_flat ( game, 5.0, 0.0, lathe::COLLIDER_2D_BOX, true );
	world::entity bob = bodies_flat ( game, 10.0, 0.0, lathe::COLLIDER_2D_CIRCLE, true );
	lathe::joint_2d pin;
	lathe::joint_2d rail;
	lathe::joint_2d cord;

	pin.motor = true;
	pin.motor_speed = 45.0f;
	rail.kind = lathe::JOINT_2D_SLIDER;
	rail.motor = true;
	rail.motor_speed = 1.0f;
	rail.limited = true;
	rail.upper = 2.0f;
	cord.kind = lathe::JOINT_2D_DISTANCE;
	cord.far_end = { 10.0f, 3.0f };
	add ( wheel, pin );
	add ( lift, rail );
	add ( bob, cord );
	bodies_run ( bench, 60 );
	report.close ( read ( wheel ).moved, 45.0, 0.5, "a pin's motor turns a circle 45 degrees in a second" );
	report.close ( read ( lift ).moved, 1.0, 0.02, "a slider lifts a box a meter in a second" );
	bodies_run ( bench, 120 );

	double height = 0.0;
	double held = 0.0;

	stock::bytes_copy ( &height, world::world_read ( game, lift, game.types.position_2d ) + 8, 8 );
	stock::bytes_copy ( &held, world::world_read ( game, bob, game.types.position_2d ) + 8, 8 );
	report.close ( height, 2.0, 0.005, "up to its limit" );
	report.close ( held, 0.0, 0.002, "and a cord holds a circle 3 meters under its far end" );
	report.close ( read ( bob ).force, 9.81, 0.02, "with the force of its weight" );

}

void tests::jointing_flat_joints_pull_rub_and_follow ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	auto add = [ & ] ( double x, const lathe::joint_2d& made, lathe::vector2 speed, float spin ) {

		world::entity one = bodies_flat ( game, x, 0.0, lathe::COLLIDER_2D_BOX, true );
		lathe::rigid_body_2d* body = world::cells_edit < lathe::rigid_body_2d > ( game, one, game.types.rigid_body_2d );

		body->gravity_scale = 0.0f;
		body->linear_damping = 0.0f;
		body->angular_damping = 0.0f;
		body->mass = 1.0f;
		body->velocity = speed;
		body->angular_velocity = spin;
		stock::bytes_copy ( world::world_add ( game, one, game.types.joint_2d ), &made, sizeof ( made ) );

		return one;

	};

	auto where = [ & ] ( world::entity one ) {

		stock::vector2d at;

		stock::bytes_copy ( &at, world::world_read ( game, one, game.types.position_2d ), 16 );

		return at;

	};

	auto body_of = [ & ] ( world::entity one ) {

		lathe::rigid_body_2d now;

		world::cells_read ( game, one, game.types.rigid_body_2d, now );

		return now;

	};

	lathe::joint_2d rub;
	lathe::joint_2d pull;
	lathe::joint_2d follow;

	rub.kind = lathe::JOINT_2D_RUB;
	rub.motor_strength = 2.0f;
	rub.turn_most = 0.25f;
	pull.kind = lathe::JOINT_2D_PULL;
	pull.motor_strength = 5.0f;
	pull.hertz = 0.5f;
	pull.damping = 1.0f;
	pull.far_end = { 23.0f, 4.0f };
	follow.kind = lathe::JOINT_2D_FOLLOW;
	follow.hertz = 3.0f;
	follow.damping = 1.0f;
	follow.far_end = { 31.0f, 1.0f };
	follow.angle = 90.0f;

	world::entity slowed = add ( 0.0, rub, { 3.0f, 4.0f }, 0.0f );
	world::entity spun = add ( 10.0, rub, { }, 6.0f );
	world::entity drawn = add ( 20.0, pull, { }, 0.0f );
	world::entity held = add ( 30.0, follow, { }, 0.0f );

	bodies_run ( bench, 30 );

	lathe::vector2 speed = body_of ( drawn ).velocity;

	report.close ( stock::sqrt ( speed.x * speed.x + speed.y * speed.y ), 2.5, 0.1, "5 newtons draw a kilogram to 2.5 m/s in half a second, on a slant too" );
	bodies_run ( bench, 30 );
	speed = body_of ( slowed ).velocity;

	report.close ( stock::sqrt ( speed.x * speed.x + speed.y * speed.y ), 3.0, 0.01, "2 newtons of rubbing take 2 m/s off a kilogram in a second, on a slant too" );
	report.close ( body_of ( spun ).angular_velocity, 4.5, 0.01, "and a quarter newton meter slows its turning" );
	bodies_run ( bench, 240 );
	speed = body_of ( slowed ).velocity;
	report.close ( stock::sqrt ( speed.x * speed.x + speed.y * speed.y ), 0.0, 0.0001, "rubbing brings it to rest and never drives it back" );
	report.close ( where ( slowed ).x, 3.75, 0.05, "after the 6.25 meters the sums say" );
	report.close ( where ( slowed ).y, 5.0, 0.05, "along its own line" );
	report.close ( where ( drawn ).x, 23.0, 0.01, "a pull ends at its far end" );
	report.close ( where ( drawn ).y, 4.0, 0.01, "in both directions" );
	report.close ( where ( held ).x, 31.0, 0.005, "a body that follows ends at its place" );
	report.close ( where ( held ).y, 1.0, 0.005, "in both directions" );

	float turned = 0.0f;

	world::cells_read ( game, held, game.types.rotation_2d, turned );
	report.close ( stock::degrees ( turned ), 90.0, 0.2, "and at its angle" );
	world::cells_edit < lathe::joint_2d > ( game, held, game.types.joint_2d )->angle = 0.0f;
	bodies_run ( bench, 120 );
	world::cells_read ( game, held, game.types.rotation_2d, turned );
	report.close ( stock::degrees ( turned ), 0.0, 0.2, "which can change while it runs" );

}

void tests::jointing_scene ( bodies_bench& bench ) {

	bodies_bench_start ( bench );

	world::world& game = bench.game;

	bodies_size ( game, bodies_solid ( game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 40.0f, 1.0f, 40.0f );

	world::entity before;
	lathe::joint_3d link;

	for ( int32_t i = 0; i < 12; i++ ) {

		world::entity one = jointing_ball ( game, i * 1.1, 8.0, 0.0 );

		link.kind = i % 3 == 0 ? lathe::JOINT_BALL : i % 3 == 1 ? lathe::JOINT_CONE : lathe::JOINT_SPRING;
		link.to = i == 0 ? lathe::entity ( ) : jointing_name ( before );
		link.anchor = { -0.55f, 0.0f, 0.0f };
		link.far_end = { 0.55f, 0.0f, 0.0f };
		link.swing = { 30.0f, 50.0f };
		jointing_add ( game, one, link );
		before = one;

	}

	world::entity car = bodies_solid ( game, 0.0, 1.0, 8.0, TYPES_COLLIDER_BOX, true );

	bodies_size ( game, car, 3.0f, 0.4f, 1.2f );

	for ( int32_t w = 0; w < 4; w++ ) {

		lathe::joint_3d axle;

		axle.kind = lathe::JOINT_WHEEL;
		axle.to = jointing_name ( car );
		axle.axis = { 0.0f, 0.0f, 1.0f };
		axle.side = { 0.0f, 1.0f, 0.0f };
		axle.limited = true;
		axle.lower = -0.1f;
		axle.upper = 0.1f;
		axle.hertz = 4.0f;
		axle.motor = w < 2;
		axle.motor_speed = -300.0f;
		axle.motor_strength = 20.0f;
		jointing_add ( game, jointing_ball ( game, w % 2 ? 1.2 : -1.2, 0.6, w < 2 ? 7.0 : 9.0 ), axle );

	}

}

uint64_t tests::jointing_hash ( const world::world& game ) {

	uint64_t hash = bodies_hash ( game );

	for ( const world::table& rows : game.tables )
		for ( int32_t c = 0; c < rows.chunks.count ( ) && world::table_column_of ( rows, game.types.joint_3d ) != TABLE_NO_COLUMN; c++ )
			for ( int32_t r = 0; r < rows.chunks [ c ].rows; r++ )
				hash = stock::hash_bytes ( world::world_read ( game, world::table_entities ( rows, c ) [ r ], game.types.joint_3d ), sizeof ( lathe::joint_3d ), hash );

	return hash;

}

void tests::jointing_scene_ends_in_fixed_bits ( check& report ) {

	bodies_bench bench;
	bodies_bench many;
	jobs::pool workers;
	world::snapshot mark;
	stock::writer line;

	jointing_scene ( bench );
	bodies_run ( bench, 100 );
	world::snapshot_take ( bench.game, mark );
	bodies_run ( bench, 200 );

	uint64_t hash = jointing_hash ( bench.game );

	line.add ( "a chain and a car on four driven wheels run 300 ticks end in the bits this test fixes for every system and build, got 0x" ).hex ( hash, 16 );
	report.expect ( hash == JOINTING_SCENE_HASH, line.get ( ) );
	world::snapshot_restore ( bench.game, mark );
	bodies_run ( bench, 200 );
	report.expect ( jointing_hash ( bench.game ) == hash, "going back 200 ticks and running them again gives the same bits" );
	jointing_scene ( many );
	workers.start ( 8 );
	many.plan.workers = &workers;
	bodies_run ( many, 300 );
	workers.stop ( );
	report.expect ( jointing_hash ( many.game ) == hash, "and so do eight workers" );

}

void tests::jointing_editor_adds_joints ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::action_result solids [ 2 ];

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	auto joined = [ & ] ( const char* kind, const stock::text& id, const stock::text& to ) {

		return workshop::actions_command ( registry, at, stock::writer ( ).add ( "joint_add kind=" ).add ( kind ).add ( " id=" ).add ( id ).add ( " to=" ).add ( to ).get ( ) );

	};

	auto found = [ & ] ( const stock::text& id ) {

		return world::scenes_find ( bench.game, workshop::actions_id ( id.get ( ) ) );

	};

	for ( workshop::action_result& solid : solids )
		solid = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );

	report.expect ( !joined ( "hinge", solids [ 0 ].value, "none" ).fine, "an entity with no body is refused" );

	for ( workshop::action_result& solid : solids )
		workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add id=" ).add ( solid.value ).get ( ) );

	int32_t steps = bench.doc.at;
	workshop::action_result door = joined ( "hinge", solids [ 0 ].value, "none" );
	workshop::action_result axle = joined ( "wheel", solids [ 1 ].value, solids [ 0 ].value );
	world::entity second = found ( solids [ 1 ].value );

	if ( !report.expect ( door.fine && axle.fine && bench.doc.at == steps + 2, axle.message.get ( ) ) )
		return;

	lathe::joint_3d wheel = jointing_read ( bench.game, second );

	report.expect ( jointing_read ( bench.game, found ( solids [ 0 ].value ) ).kind == lathe::JOINT_HINGE, "a hinge goes on the body, as one step" );
	report.expect ( wheel.kind == lathe::JOINT_WHEEL && wheel.limited && wheel.upper == 0.1f && wheel.to.index == found ( solids [ 0 ].value ).index, "a wheel joins the other body with ten centimeters of travel" );
	report.expect ( !joined ( "ball", solids [ 0 ].value, "none" ).fine && !joined ( "ball", solids [ 0 ].value, solids [ 0 ].value ).fine, "a second joint and a joint to itself are refused" );

	workshop::action_result gear = joined ( "gear", solids [ 0 ].value, solids [ 1 ].value );

	if ( !report.expect ( gear.fine, gear.message.get ( ) ) )
		return;

	lathe::joint_3d teeth = jointing_read ( bench.game, found ( gear.value ) );

	report.expect ( teeth.kind == lathe::JOINT_GEAR && teeth.body.index == found ( solids [ 0 ].value ).index && teeth.to.index == second.index, "a gear is an entity of its own that names both" );

	workshop::action_result flat = workshop::actions_command ( registry, at, "entity_create_2d kind=box x=3 y=2" );

	workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add id=" ).add ( flat.value ).get ( ) );
	report.expect ( !joined ( "cone", flat.value, "none" ).fine, "a 2D body takes no cone" );
	report.expect ( joined ( "spring", flat.value, "none" ).fine, "but takes a spring" );

	lathe::joint_2d hung;

	stock::bytes_copy ( &hung, world::world_read ( bench.game, found ( flat.value ), bench.game.types.joint_2d ), sizeof ( hung ) );
	report.expect ( hung.kind == lathe::JOINT_2D_SPRING && hung.far_end.x == 3.0f && hung.far_end.y == 3.0f, "hung from a meter above it" );

	workshop::action_result other = workshop::actions_command ( registry, at, "entity_create_2d kind=box x=5 y=1" );

	workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add id=" ).add ( other.value ).get ( ) );
	report.expect ( !joined ( "follow", solids [ 1 ].value, "none" ).fine, "a 3D body takes no follow" );
	report.expect ( joined ( "follow", other.value, flat.value ).fine, "a 2D body does" );
	stock::bytes_copy ( &hung, world::world_read ( bench.game, found ( other.value ), bench.game.types.joint_2d ), sizeof ( hung ) );
	report.expect ( hung.kind == lathe::JOINT_2D_FOLLOW && hung.far_end.x == 2.0f && hung.far_end.y == -1.0f && hung.angle == 0.0f, "and keeps the place it has beside the other" );

}

void tests::jointing_outlines_show_what_is_free ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	stock::list < stock::vector3d > lines;
	lathe::joint_3d hinge;

	bodies_bench_start ( bench );

	world::entity door = bodies_solid ( game, 2.0, 1.0, 0.0, TYPES_COLLIDER_BOX, true );

	report.expect ( !play::joint_lines ( game, door, false, lines ), "a body with no joint has no joint outline" );
	hinge.kind = lathe::JOINT_HINGE;
	hinge.anchor = { -1.0f, 0.0f, 0.0f };
	hinge.limited = true;
	hinge.upper = 90.0f;
	hinge.motor = true;
	hinge.motor_speed = 90.0f;
	jointing_add ( game, door, hinge );

	if ( !report.expect ( play::joint_lines ( game, door, false, lines ) && lines.count ( ) == 60, "a limited hinge draws its axis, its arm, an arc and the arc's two ends" ) )
		return;

	auto near = [ ] ( stock::vector3d a, stock::vector3d b ) {

		return stock::abs ( a.x - b.x ) + stock::abs ( a.y - b.y ) + stock::abs ( a.z - b.z ) < 0.03;

	};

	report.expect ( near ( lines [ 1 ], { 1.0, 1.0, 0.0 } ) && near ( lines [ 57 ], { 1.3, 1.0, 0.0 } ) && near ( lines [ 59 ], { 1.0, 1.0, -0.3 } ), "from the side it starts on to a quarter turn about its axis" );
	bodies_run ( bench, 60 );
	report.expect ( play::joint_lines ( game, door, false, lines ) && near ( lines [ 7 ], { 1.0, 1.0, -0.3 } ) && near ( lines [ 57 ], { 1.3, 1.0, 0.0 } ), "and as it turns the arm moves over an arc that stays" );

}

void tests::jointing_tests ( suite& into ) {

	into.add ( "jointing_ropes_hold_what_hangs_from_them", jointing_ropes_hold_what_hangs_from_them );
	into.add ( "jointing_motors_turn_to_their_limits", jointing_motors_turn_to_their_limits );
	into.add ( "jointing_pulls_and_poses_reach_their_targets", jointing_pulls_and_poses_reach_their_targets );
	into.add ( "jointing_gears_pass_a_motor_on", jointing_gears_pass_a_motor_on );
	into.add ( "jointing_breaks_under_a_load_and_mends", jointing_breaks_under_a_load_and_mends );
	into.add ( "jointing_wakes_what_it_joins", jointing_wakes_what_it_joins );
	into.add ( "jointing_flat_joints_turn_and_slide_in_their_plane", jointing_flat_joints_turn_and_slide_in_their_plane );
	into.add ( "jointing_flat_joints_pull_rub_and_follow", jointing_flat_joints_pull_rub_and_follow );
	into.add ( "jointing_scene_ends_in_fixed_bits", jointing_scene_ends_in_fixed_bits );
	into.add ( "jointing_editor_adds_joints", jointing_editor_adds_joints );
	into.add ( "jointing_outlines_show_what_is_free", jointing_outlines_show_what_is_free );

}