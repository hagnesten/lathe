#include "tests/ahead_tests/ahead_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/vehicles_tests/vehicles_tests.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/forming/forming.h"
#include "play/reach_lines/reach_lines.h"
#include "play/vehicles/vehicles.h"
#include "workshop/actions/actions.h"
#include "world/scenes/scenes.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::ahead_drive ( world::system_context& context ) {

	world::world& in = *context.in;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.net_input, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t row = 0; row < chunk.count; row++ ) {

			float speed = reinterpret_cast < const lathe::net_input* > ( chunk.arrays [ 0 ] ) [ row ].move.x * AHEAD_TESTS_SPEED;
			lathe::rigid_body_3d solid;
			lathe::rigid_body_2d plain;

			if ( world::cells_read ( in, chunk.ids [ row ], in.types.rigid_body_3d, solid ) ) {

				solid.velocity.x = speed;
				solid.asleep = false;
				world::cells_write ( in, chunk.ids [ row ], in.types.rigid_body_3d, solid );

			}

			if ( world::cells_read ( in, chunk.ids [ row ], in.types.rigid_body_2d, plain ) ) {

				plain.velocity.x = speed;
				plain.asleep = false;
				world::cells_write ( in, chunk.ids [ row ], in.types.rigid_body_2d, plain );

			}

		}

	}

}

double tests::ahead_place ( const world::world& in, world::entity one ) {

	net::ahead_spot spot;

	net::ahead_spot_read ( in, one, spot );

	return spot.place.x;

}

world::entity tests::ahead_thing ( world::world& in, bool flat, bool still, double x, double y, float wide, float high ) {

	world::entity made = flat ? bodies_flat ( in, x, y, lathe::COLLIDER_2D_BOX, !still ) : bodies_solid ( in, x, y, 0.0, TYPES_COLLIDER_BOX, !still );

	bodies_size ( in, made, wide, high, wide );

	return made;

}

world::entity tests::ahead_cushion ( world::world& in, double x, double y ) {

	world::entity made = world::world_create ( in );
	lathe::soft_body_3d how;

	how.shape = lathe::SOFT_BOX;
	how.cells = 3;
	how.mass = 4.0f;
	how.friction = 0.3f;
	world::cells_put ( in, made, in.types.position, stock::vector3d { x, y, 0.0 } );
	world::cells_put ( in, made, in.types.rotation, stock::quaternion ( ) );
	world::cells_put ( in, made, in.types.soft_body_3d, how );

	return made;

}

bool tests::ahead_bench::open ( check& report, bool plane, float reach ) {

	net::sim_settings rough;
	world::system_record drive;

	rough.delay = 100000000ll;
	rough.jitter = 5000000ll;
	rough.loss = 0.02f;
	rough.seed = 91;
	flat = plane;
	drive.name = stock::text ( "ahead_drive" );
	drive.run = ahead_drive;
	drive.module = -1;
	world::schedule_add ( match.server_plan, drive );
	world::schedule_add ( match.client_plan, drive );
	play::bodies_add ( match.server_plan );
	play::bodies_add ( match.client_plan );

	if ( !report.expect ( prediction_open ( match, &rough, 2.0 ), "a player connects through 100 ms each way with 2% loss" ) )
		return false;

	world::world& in = match.server;
	lathe::net_entity tag;
	lathe::net_ahead rule;

	world::world_destroy ( in, match.avatar );
	match.avatar = world::entity ( );
	ahead_thing ( in, flat, true, 0.0, -0.5, 80.0f, 1.0f );
	ahead_thing ( match.client, flat, true, 0.0, -0.5, 80.0f, 1.0f );
	crate = soft ? ahead_cushion ( in, 2.0, 0.5 ) : ahead_thing ( in, flat, false, 2.0, 0.5, 1.0f, 1.0f );
	player = ahead_thing ( in, flat, false, 0.0, 0.5, 0.8f, 1.0f );
	world::cells_put ( in, crate, in.types.net_entity, tag );
	tag.owner = match.player.slot;
	world::cells_put ( in, player, in.types.net_entity, tag );
	world::cells_put ( in, player, in.types.net_input, lathe::net_input ( ) );
	rule.reach = reach;

	if ( reach > 0.0f ) {

		world::cells_put ( in, crate, in.types.net_ahead, rule );
		world::cells_put ( in, player, in.types.net_ahead, rule );

	}

	places.fill ( AHEAD_TESTS_KEPT, 0.0 );

	for ( int32_t i = 0; i < PREDICTION_RATE * 2; i++ )
		step ( 0.0f );

	seen = net::ids_local ( match.player.replicas.ids, net::ids_net ( match.authority.replicas.ids, crate ) );

	return report.expect ( net::client_side_owned ( match.player ).valid ( ) && seen.valid ( ), "and is given a body to move and a crate to push" );

}

void tests::ahead_bench::step ( float move ) {

	lathe::input given;

	given.move.x = move;
	prediction_step ( match, given );
	places [ static_cast < int32_t > ( match.authority.tick % AHEAD_TESTS_KEPT ) ] = ahead_place ( match.server, crate );

}

tests::ahead_walk tests::ahead_push ( check& report, bool flat, float reach, bool soft ) {

	ahead_bench bench;
	ahead_walk walk;
	stock::list < double > guessed;
	stock::list < int64_t > ticks;
	double before = 2.0;

	bench.soft = soft;

	if ( !bench.open ( report, flat, reach ) )
		return walk;

	for ( int32_t t = 0; t < PREDICTION_RATE * 4; t++ ) {

		bench.step ( t < PREDICTION_RATE * 3 ? 1.0f : 0.0f );
		guessed.push ( ahead_place ( bench.match.client, bench.seen ) );
		ticks.push ( bench.match.player.tick );
		net::client_side_view_begin ( bench.match.player, 0.0 );

		double crate = ahead_place ( bench.match.client, bench.seen );
		double player = ahead_place ( bench.match.client, bench.match.player.owned );

		net::client_side_view_end ( bench.match.player );
		walk.jump = stock::max ( walk.jump, stock::abs ( crate - before ) );
		walk.overlap = stock::max ( walk.overlap, player + 0.9 - crate );
		before = crate;

	}

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		bench.step ( 0.0f );

	for ( int32_t i = 0; i < guessed.count ( ); i++ ) {

		double was = bench.places [ static_cast < int32_t > ( ticks [ i ] % AHEAD_TESTS_KEPT ) ];

		walk.apart = stock::max ( walk.apart, stock::abs ( guessed [ i ] - was ) );

	}

	walk.last = stock::abs ( ahead_place ( bench.match.client, bench.seen ) - ahead_place ( bench.match.server, bench.crate ) );
	walk.moved = ahead_place ( bench.match.server, bench.crate ) - 2.0;
	walk.corrections = bench.match.player.ahead.corrections;

	return walk;

}

void tests::ahead_a_pushed_crate_moves_with_its_player ( check& report ) {

	for ( int32_t flat = 0; flat < 2; flat++ ) {

		ahead_walk late = ahead_push ( report, flat == 1, 0.0f );
		ahead_walk now = ahead_push ( report, flat == 1, 8.0f );
		stock::writer said;

		said.add ( flat ? "2D: " : "3D: " ).add ( "pushed " ).fixed ( now.moved, 2 ).add ( " m, at worst " ).fixed ( now.apart, 4 ).add ( " m from where the server has it on the same tick, " ).fixed ( late.apart, 4 ).add ( " m without; drawn " ).fixed ( now.overlap, 4 ).add ( " m into the player, " ).fixed ( late.overlap, 4 ).add ( " m without; longest step " ).fixed ( now.jump, 4 ).add ( " m, " ).fixed ( late.jump, 4 ).add ( " m without; corrected " ).number ( now.corrections ).add ( " times" );
		report.expect ( now.moved > 5.0 && late.moved > 5.0, said.get ( ) );
		report.expect ( now.apart < 0.05 && late.apart > 0.3, said.get ( ) );
		report.expect ( now.overlap < 0.03 && late.overlap > 0.3, said.get ( ) );
		report.expect ( now.jump < 0.08, said.get ( ) );
		report.expect ( now.last < 0.003, "and at rest both have it in the same place" );

	}

}

void tests::ahead_a_pushed_cushion_moves_with_its_player ( check& report ) {

	ahead_walk late = ahead_push ( report, false, 0.0f, true );
	ahead_walk now = ahead_push ( report, false, 8.0f, true );
	stock::writer said;

	play::forming_close ( );
	said.add ( "a soft box pushed " ).fixed ( now.moved, 2 ).add ( " m, at worst " ).fixed ( now.apart, 4 ).add ( " m from where the server has it on the same tick, " ).fixed ( late.apart, 4 ).add ( " m without; longest step " ).fixed ( now.jump, 4 ).add ( " m, " ).fixed ( late.jump, 4 ).add ( " m without; at rest " ).fixed ( now.last, 4 ).add ( " m apart; corrected " ).number ( now.corrections ).add ( " times" );
	report.expect ( now.moved > 5.0 && late.moved > 5.0, said.get ( ) );
	report.expect ( now.apart < 0.05 && late.apart > 0.3, said.get ( ) );
	report.expect ( now.jump < 0.08, said.get ( ) );
	report.expect ( now.last < 0.003, said.get ( ) );

}

void tests::ahead_a_crate_left_behind_goes_back_to_the_server ( check& report ) {

	ahead_bench bench;

	if ( !bench.open ( report, false, 3.0f ) )
		return;

	net::client_side& player = bench.match.player;
	double before = ahead_place ( bench.match.client, bench.seen );
	double jump = 0.0;
	bool with = player.ahead.bodies.count ( ) == 1;

	for ( int32_t t = 0; t < PREDICTION_RATE * 4; t++ ) {

		if ( t == PREDICTION_RATE )
			world::cells_edit < lathe::rigid_body_3d > ( bench.match.server, bench.crate, bench.match.server.types.rigid_body_3d )->velocity.x = 6.0f;

		bench.step ( t < PREDICTION_RATE ? 0.0f : -1.0f );
		net::client_side_view_begin ( player, 0.0 );

		double now = ahead_place ( bench.match.client, bench.seen );

		net::client_side_view_end ( player );
		jump = stock::max ( jump, stock::abs ( now - before ) );
		before = now;

	}

	report.expect ( with, "a crate within reach is moved ahead" );
	report.expect ( player.ahead.bodies.empty ( ), "one the player has left is not" );
	report.close ( before, ahead_place ( bench.match.server, bench.crate ), 0.003, "and is drawn where the server has it" );
	report.expect ( jump < 0.2, stock::writer ( ).add ( "struck by the server at 6 m/s and left behind, it is never drawn more than " ).fixed ( jump, 3 ).add ( " m further from one tick to the next" ).get ( ) );

}

void tests::ahead_shots_meet_it_where_the_player_saw_it ( check& report ) {

	ahead_bench bench;

	if ( !bench.open ( report, false, 8.0f ) )
		return;

	world::world& in = bench.match.server;
	const float from [ 3 ] = { 0.0f, 0.5f, 5.0f };
	const float toward [ 3 ] = { 0.0f, 0.0f, -1.0f };
	const float aside [ 3 ] = { 4.0f, 0.5f, 5.0f };
	lathe::hit found;
	stock::vector3d there = { 4.0, 0.5, 0.0 };

	world::cells_write ( in, bench.crate, in.types.position, there );
	report.expect ( net::server_side_ray ( bench.match.authority, bench.player, aside, toward, 20.0f, 0xFFFFFFFFu, world::entity ( ), 0.0f, found ), "a crate moved ahead is met where it is now, for that is where its player saw it" );
	world::world_remove ( in, bench.crate, in.types.net_ahead );
	report.expect ( !net::server_side_ray ( bench.match.authority, bench.player, aside, toward, 20.0f, 0xFFFFFFFFu, world::entity ( ), 0.0f, found ), "any other is met where it was drawn, late" );
	report.expect ( !net::server_side_ray ( bench.match.authority, world::entity ( ), from, toward, 20.0f, 0xFFFFFFFFu, bench.player, 0.0f, found ), "and a line past both meets nothing" );

}

void tests::ahead_a_pushed_stack_falls_alike_for_all ( check& report ) {

	ahead_bench bench;
	world::entity stack [ 2 ];
	world::entity mine [ 2 ];
	lathe::net_ahead rule;
	double apart = 0.0;
	double jump = 0.0;
	stock::vector3d before [ 2 ];

	if ( !bench.open ( report, false, 8.0f ) )
		return;

	world::world& in = bench.match.server;
	world::world& own = bench.match.client;

	for ( int32_t i = 0; i < 2; i++ ) {

		stack [ i ] = ahead_thing ( in, false, false, 2.0, 1.5 + i, 1.0f, 1.0f );
		world::cells_put ( in, stack [ i ], in.types.net_entity, lathe::net_entity ( ) );
		world::cells_put ( in, stack [ i ], in.types.net_ahead, rule );

	}

	for ( int32_t i = 0; i < PREDICTION_RATE * 2; i++ )
		bench.step ( 0.0f );

	for ( int32_t i = 0; i < 2; i++ ) {

		mine [ i ] = net::ids_local ( bench.match.player.replicas.ids, net::ids_net ( bench.match.authority.replicas.ids, stack [ i ] ) );

		if ( !report.expect ( mine [ i ].valid ( ), "the player is given the crates on top" ) )
			return;

		before [ i ] = bodies_where ( own, mine [ i ] );

	}

	for ( int32_t t = 0; t < PREDICTION_RATE * 6; t++ ) {

		bench.step ( t < PREDICTION_RATE * 3 ? 1.0f : 0.0f );
		net::client_side_view_begin ( bench.match.player, 0.0 );

		for ( int32_t i = 0; i < 2; i++ ) {

			stock::vector3d now = bodies_where ( own, mine [ i ] );

			jump = stock::max ( jump, stock::length ( now - before [ i ] ) );
			before [ i ] = now;

		}

		net::client_side_view_end ( bench.match.player );

	}

	for ( int32_t i = 0; i < 2; i++ )
		apart = stock::max ( apart, stock::length ( bodies_where ( own, mine [ i ] ) - bodies_where ( in, stack [ i ] ) ) );

	report.expect ( bench.match.player.ahead.bodies.count ( ) == 3, "the player moves all three crates at once" );
	report.expect ( apart < 0.003, stock::writer ( ).add ( "a pushed stack comes to rest in the same place for both, apart by " ).fixed ( apart, 4 ).add ( " m" ).get ( ) );
	report.expect ( jump < 0.2, stock::writer ( ).add ( "and no crate is drawn more than " ).fixed ( jump, 3 ).add ( " m further from one tick to the next" ).get ( ) );

}

void tests::ahead_pedals ( world::system_context& context ) {

	world::world& in = *context.in;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.net_input, world::query_access::READ );
	world::query_add ( all, in.types.vehicle, world::query_access::WRITE );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t row = 0; row < chunk.count; row++ ) {

			const lathe::net_input& given = reinterpret_cast < const lathe::net_input* > ( chunk.arrays [ 0 ] ) [ row ];
			lathe::vehicle& car = reinterpret_cast < lathe::vehicle* > ( chunk.arrays [ 1 ] ) [ row ];

			car.throttle = given.move.y;
			car.steer = given.move.x;
			car.brake = given.move.y == 0.0f ? 1.0f : 0.0f;

		}

	}

}

bool tests::ahead_ride::open ( check& report ) {

	net::sim_settings rough;
	world::system_record drive;

	rough.delay = 100000000ll;
	rough.jitter = 5000000ll;
	rough.loss = 0.02f;
	rough.seed = 91;
	drive.name = stock::text ( "ahead_pedals" );
	drive.run = ahead_pedals;
	drive.module = -1;
	world::schedule_add ( match.server_plan, drive );
	world::schedule_add ( match.client_plan, drive );
	play::bodies_add ( match.server_plan );
	play::bodies_add ( match.client_plan );

	if ( !report.expect ( prediction_open ( match, &rough, 2.0 ), "a player connects through 100 ms each way with 2% loss" ) )
		return false;

	world::world& in = match.server;
	lathe::net_entity tag;

	world::world_destroy ( in, match.avatar );
	match.avatar = world::entity ( );
	vehicles_ground ( in, 0.0 );
	vehicles_ground ( match.client, 0.0 );
	car = vehicles_make ( in, lathe::vehicle ( ), 0.0, 0.6, 0.0, wheels );
	tag.owner = match.player.slot;
	world::cells_put ( in, car, in.types.net_entity, tag );
	world::cells_put ( in, car, in.types.net_input, lathe::net_input ( ) );
	world::cells_put ( in, car, in.types.net_ahead, lathe::net_ahead ( ) );
	places.resize ( AHEAD_TESTS_KEPT );

	for ( int32_t i = 0; i < PREDICTION_RATE * 4; i++ ) {

		step ( 0.0f, 0.0f );
		seen = net::client_side_owned ( match.player );

	}

	stock::list < world::entity > found;

	if ( seen.valid ( ) )
		play::vehicles_wheels ( match.client, seen, found );

	for ( int32_t w = 0; w < found.count ( ) && w < 4; w++ )
		seen_wheels [ w ] = found [ w ];

	return report.expect ( found.count ( ) == 4, "and is given a car with its four wheels" );

}

void tests::ahead_ride::step ( float pedal, float steer ) {

	lathe::input given;

	given.move = { steer, pedal };
	prediction_step ( match, given );
	places [ static_cast < int32_t > ( match.authority.tick % AHEAD_TESTS_KEPT ) ] = bodies_where ( match.server, car );

}

double tests::ahead_ride::apart ( ) const {

	return stock::length ( bodies_where ( match.client, seen ) - bodies_where ( match.server, car ) );

}

void tests::ahead_a_driven_car_answers_at_once ( check& report ) {

	ahead_ride ride;
	stock::list < stock::vector3d > guessed;
	stock::list < int64_t > ticks;
	double apart = 0.0;

	if ( !ride.open ( report ) )
		return;

	stock::vector3d start = bodies_where ( ride.match.client, ride.seen );
	int64_t before = ride.match.player.corrections;

	for ( int32_t t = 0; t < PREDICTION_RATE * 6; t++ ) {

		ride.step ( t < PREDICTION_RATE * 4 ? 1.0f : -1.0f, t < PREDICTION_RATE ? 0.0f : 0.4f );
		guessed.push ( bodies_where ( ride.match.client, ride.seen ) );
		ticks.push ( ride.match.player.tick );

		if ( t == PREDICTION_RATE / 8 )
			report.expect ( stock::length ( guessed.back ( ) - start ) > 0.01 && stock::length ( bodies_where ( ride.match.server, ride.car ) - start ) < 0.005, "it moves off before the server has heard of it" );

	}

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		ride.step ( 0.0f, 0.0f );

	for ( int32_t i = 0; i < guessed.count ( ); i++ )
		apart = stock::max ( apart, stock::length ( guessed [ i ] - ride.places [ static_cast < int32_t > ( ticks [ i ] % AHEAD_TESTS_KEPT ) ] ) );

	int64_t corrections = ride.match.player.corrections - before;
	stock::writer said;

	said.add ( "driven " ).fixed ( stock::length ( guessed.back ( ) - start ), 1 ).add ( " m through a curve and braked, at worst " ).fixed ( apart, 4 ).add ( " m from where the server has it on the same tick, corrected " ).number ( corrections ).add ( " times" );
	report.expect ( stock::length ( guessed.back ( ) - start ) > 15.0 && apart < 0.01, said.get ( ) );
	report.same ( corrections, 9, "corrected six times for its turning speed while its tires settle, once for its speed along and twice for its engine speed" );

}

void tests::ahead_a_struck_car_is_put_right_with_its_wheels ( check& report ) {

	ahead_ride ride;
	double most = 0.0;
	double lift = 0.0;

	if ( !ride.open ( report ) )
		return;

	for ( int32_t i = 0; i < PREDICTION_RATE * 2; i++ )
		ride.step ( 0.6f, 0.0f );

	world::cells_edit < lathe::rigid_body_3d > ( ride.match.server, ride.car, ride.match.server.types.rigid_body_3d )->velocity.x += 3.0f;

	int64_t before = ride.match.player.corrections;

	for ( int32_t i = 0; i < PREDICTION_RATE * 3; i++ ) {

		ride.step ( i < PREDICTION_RATE ? 0.6f : -1.0f, 0.0f );
		most = stock::max ( most, ride.match.player.correction_last );

	}

	for ( int32_t i = 0; i < PREDICTION_RATE * 3; i++ )
		ride.step ( 0.0f, 0.0f );

	for ( int32_t w = 0; w < 4; w++ )
		lift = stock::max ( lift, static_cast < double > ( stock::abs ( vehicles_wheel ( ride.match.client, ride.seen_wheels [ w ] ).lift - vehicles_wheel ( ride.match.server, ride.wheels [ w ] ).lift ) ) );

	int64_t corrections = ride.match.player.corrections - before;
	stock::writer said;

	said.add ( "struck at 3 m/s where only the server knows, it is moved by up to " ).fixed ( most, 3 ).add ( " m and corrected " ).number ( corrections ).add ( " times, and ends " ).fixed ( ride.apart ( ), 4 ).add ( " m apart, its wheels " ).fixed ( lift, 5 ).add ( " m" );
	report.expect ( corrections > 0 && corrections < PREDICTION_RATE, said.get ( ) );
	report.expect ( ride.apart ( ) < 0.005 && lift < 0.001, said.get ( ) );

}

void tests::ahead_the_wheels_of_another_car_roll ( check& report ) {

	ahead_ride ride;
	stock::list < world::entity > found;
	world::entity wheels [ 4 ];
	world::entity other;
	int32_t turned = 0;
	double off = 0.0;

	if ( !ride.open ( report ) )
		return;

	world::world& in = ride.match.server;
	world::world& out = ride.match.client;
	lathe::vehicle how;

	how.throttle = 0.5f;

	world::entity far = vehicles_make ( in, how, 12.0, 0.6, 0.0, wheels );

	world::cells_put ( in, far, in.types.net_entity, lathe::net_entity ( ) );

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		ride.step ( 0.0f, 0.0f );

	for ( const net::mirrored& one : ride.match.player.replicas.entities )
		if ( one.spawned && world::entities_alive ( out.entities, one.local ) && world::world_has ( out, one.local, out.types.vehicle ) && !( one.local == ride.seen ) )
			other = one.local;

	if ( !report.expect ( other.valid ( ), "a car nobody near drives is seen" ) )
		return;

	play::vehicles_wheels ( out, other, found );

	if ( !report.same ( found.count ( ), 4, "with its wheels" ) )
		return;

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ ) {

		lathe::rotation before;
		lathe::rotation after;
		lathe::position place;
		lathe::position there;

		world::cells_read ( out, found [ 2 ], out.types.rotation, before );
		ride.step ( 0.0f, 0.0f );
		world::cells_read ( out, found [ 2 ], out.types.rotation, after );
		world::cells_read ( out, found [ 2 ], out.types.position, place );
		turned += stock::bytes_equal ( &before, &after, sizeof ( before ) ) ? 0 : 1;
		world::cells_read ( in, wheels [ 2 ], in.types.position, there );
		off = stock::max ( off, static_cast < double > ( stock::abs ( static_cast < float > ( place.value.y - there.value.y ) ) ) );

	}

	report.expect ( turned > PREDICTION_RATE / 4, stock::writer ( ).add ( "its wheels turn, on " ).number ( turned ).add ( " of " ).number ( PREDICTION_RATE ).add ( " ticks" ).get ( ) );
	report.expect ( off < 0.1, stock::writer ( ).add ( "and stay under it, at worst " ).fixed ( off, 3 ).add ( " m from where they are on the server" ).get ( ) );

}

void tests::ahead_is_added_and_outlined ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < stock::vector3d > outline;
	lathe::net_ahead rule;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	stock::text cube = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" ).value;
	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( cube.get ( ) ) );
	stock::writer line;

	line.add ( "ahead_add reach=5 id=" ).add ( cube );
	report.expect ( !workshop::actions_command ( registry, at, line.get ( ) ).fine, "a thing with no body cannot be pushed" );
	workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add id=" ).add ( cube ).get ( ) );

	int32_t steps = bench.doc.at;

	report.expect ( workshop::actions_command ( registry, at, line.get ( ) ).fine && bench.doc.at == steps + 1, "with one it can, in one step" );
	report.expect ( world::cells_read ( bench.game, one, bench.game.types.net_ahead, rule ) && rule.reach == 5.0f && world::world_has ( bench.game, one, bench.game.types.net_entity ), "and the server sends it" );
	report.expect ( !play::reach_lines ( bench.game, one, true, outline ), "nothing is drawn of it in the 2D view" );

	if ( !report.expect ( play::reach_lines ( bench.game, one, false, outline ) && !outline.empty ( ), "circles are drawn in the 3D view" ) )
		return;

	stock::vector3d middle = play::drawing_place ( bench.game, one ).position;
	double wrong = 0.0;

	for ( const stock::vector3d& point : outline )
		wrong = stock::max ( wrong, stock::abs ( stock::length ( point - middle ) - 5.0 ) );

	report.expect ( wrong < 1.0e-4, "every point of them as far away as the reach" );

	stock::text cushion = workshop::actions_command ( registry, at, "soft_add shape=ball" ).value;

	report.expect ( workshop::actions_command ( registry, at, stock::writer ( ).add ( "ahead_add id=" ).add ( cushion ).get ( ) ).fine, "a soft body can be pushed as well" );

}

void tests::ahead_tests ( suite& into ) {

	into.add ( "ahead_a_pushed_crate_moves_with_its_player", ahead_a_pushed_crate_moves_with_its_player );
	into.add ( "ahead_a_pushed_cushion_moves_with_its_player", ahead_a_pushed_cushion_moves_with_its_player );
	into.add ( "ahead_a_crate_left_behind_goes_back_to_the_server", ahead_a_crate_left_behind_goes_back_to_the_server );
	into.add ( "ahead_shots_meet_it_where_the_player_saw_it", ahead_shots_meet_it_where_the_player_saw_it );
	into.add ( "ahead_a_pushed_stack_falls_alike_for_all", ahead_a_pushed_stack_falls_alike_for_all );
	into.add ( "ahead_a_driven_car_answers_at_once", ahead_a_driven_car_answers_at_once );
	into.add ( "ahead_a_struck_car_is_put_right_with_its_wheels", ahead_a_struck_car_is_put_right_with_its_wheels );
	into.add ( "ahead_the_wheels_of_another_car_roll", ahead_the_wheels_of_another_car_roll );
	into.add ( "ahead_is_added_and_outlined", ahead_is_added_and_outlined );

}