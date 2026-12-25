#include "tests/prediction_tests/prediction_tests.h"
#include "tests/transport_tests/transport_tests.h"
#include "net/replication/messages/messages.h"
#include "net/sessions/ticking/ticking.h"
#include "play/bodies/bodies.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/strings/writer/writer.h"
#include "os/process/console/console.h"
#include "world/cells/cells.h"

void tests::prediction_types ( world::world& in ) {

	stock::text why;
	int32_t id = TYPES_NONE;
	world::type_record runner;
	world::type_record target;
	world::type_record tally;

	runner.name = stock::text ( "test::runner" );
	runner.size = 12;
	runner.align = 4;
	runner.replicated = true;
	runner.fields.push ( world::field_make ( "velocity", world::field_kind::RECORD, 0, 1, in.types.vector3 ) );
	world::types_add ( in.types, runner, id, why );
	target.name = stock::text ( "test::target" );
	target.size = 8;
	target.align = 4;
	target.fields.push ( world::field_make ( "speed", world::field_kind::FLOAT32, 0 ) );
	target.fields.push ( world::field_make ( "span", world::field_kind::FLOAT32, 4 ) );
	world::types_add ( in.types, target, id, why );
	tally.name = stock::text ( "test::tally" );
	tally.role = world::type_role::RESOURCE;
	tally.size = 12;
	tally.align = 4;
	tally.fields.push ( world::field_make ( "shots", world::field_kind::INT32, 0 ) );
	tally.fields.push ( world::field_make ( "hits", world::field_kind::INT32, 4 ) );
	tally.fields.push ( world::field_make ( "plain", world::field_kind::INT32, 8 ) );
	world::types_add ( in.types, tally, id, why );

	world::type_record strike;

	strike.name = stock::text ( "test::strike" );
	strike.role = world::type_role::EVENT;
	strike.size = 24;
	strike.align = 8;
	strike.flow = TYPES_FLOW_TO_CLIENTS;
	strike.guessed = true;
	strike.fields.push ( world::field_make ( "who", world::field_kind::ENTITY, 0 ) );
	strike.fields.push ( world::field_make ( "target", world::field_kind::INT32, 8 ) );
	strike.fields.push ( world::field_make ( "guess", world::field_kind::INT32, 12 ) );
	strike.fields.push ( world::field_make ( "far", world::field_kind::FLOAT32, 16 ) );
	world::types_add ( in.types, strike, id, why );

}

void tests::prediction_move ( world::system_context& context ) {

	world::world& in = *context.in;
	int32_t runner = world::types_find ( in.types, "test::runner" );
	double step = net::ticking_step ( in );
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( runner < 0 || !( step > 0.0 ) )
		return;

	world::query_add ( all, in.types.net_input, world::query_access::READ );
	world::query_add ( all, in.types.position, world::query_access::WRITE );
	world::query_add ( all, runner, world::query_access::WRITE );

	float blend = stock::min ( 1.0f, PREDICTION_ACCELERATION * static_cast < float > ( step ) );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::vector2 move = reinterpret_cast < const lathe::net_input* > ( chunk.arrays [ 0 ] ) [ r ].move;
			double* place = reinterpret_cast < double* > ( static_cast < uint8_t* > ( chunk.arrays [ 1 ] ) + static_cast < int64_t > ( r ) * 24 );
			float* velocity = reinterpret_cast < float* > ( static_cast < uint8_t* > ( chunk.arrays [ 2 ] ) + static_cast < int64_t > ( r ) * 12 );
			float wish [ 3 ] = { move.x * PREDICTION_SPEED, 0.0f, move.y * PREDICTION_SPEED };

			for ( int32_t k = 0; k < 3; k++ ) {

				velocity [ k ] += ( wish [ k ] - velocity [ k ] ) * blend;
				place [ k ] += static_cast < double > ( velocity [ k ] ) * step;

			}

		}

	}

}

void tests::prediction_targets ( world::system_context& context ) {

	world::world& in = *context.in;
	int32_t target = world::types_find ( in.types, "test::target" );
	double step = net::ticking_step ( in );
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( target < 0 || !( step > 0.0 ) )
		return;

	world::query_add ( all, target, world::query_access::WRITE );
	world::query_add ( all, in.types.position, world::query_access::WRITE );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			float* facts = reinterpret_cast < float* > ( static_cast < uint8_t* > ( chunk.arrays [ 0 ] ) + static_cast < int64_t > ( r ) * 8 );
			double* place = reinterpret_cast < double* > ( static_cast < uint8_t* > ( chunk.arrays [ 1 ] ) + static_cast < int64_t > ( r ) * 24 );

			place [ 0 ] += static_cast < double > ( facts [ 0 ] ) * step;

			if ( ( place [ 0 ] > facts [ 1 ] && facts [ 0 ] > 0.0f ) || ( place [ 0 ] < -facts [ 1 ] && facts [ 0 ] < 0.0f ) )
				facts [ 0 ] = -facts [ 0 ];

		}

	}

}

void tests::prediction_fire ( world::system_context& context ) {

	world::world& in = *context.in;
	net::server_side* authority = static_cast < net::server_side* > ( context.record->given );
	int32_t tally = world::types_find ( in.types, "test::tally" );
	int32_t target = world::types_find ( in.types, "test::target" );
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < world::entity > shooters;

	if ( !authority || tally < 0 )
		return;

	world::query_add ( all, in.types.net_input, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			if ( ( reinterpret_cast < const lathe::net_input* > ( chunk.arrays [ 0 ] ) [ r ].pressed & 1u ) != 0 )
				shooters.push ( chunk.ids [ r ] );

		}

	}

	for ( world::entity shooter : shooters ) {

		float yaw = reinterpret_cast < const lathe::net_input* > ( world::world_read ( in, shooter, in.types.net_input ) )->aim.x;
		double place [ 3 ] = { };

		stock::bytes_copy ( place, world::world_read ( in, shooter, in.types.position ), 24 );

		const float from [ 3 ] = { static_cast < float > ( place [ 0 ] ), static_cast < float > ( place [ 1 ] ) + 1.0f, static_cast < float > ( place [ 2 ] ) };
		const float toward [ 3 ] = { stock::sin ( yaw ), 0.0f, stock::cos ( yaw ) };
		lathe::hit seen;
		lathe::hit now_hit;
		bool hit = net::server_side_ray ( *authority, shooter, from, toward, 100.0f, 0xFFFFFFFFu, world::entity ( ), 0.0f, seen );
		bool plain = play::bodies_ray ( in, false, from, toward, 100.0f, 0xFFFFFFFFu, shooter, now_hit );
		world::entity what;
		world::entity plain_what;

		stock::bytes_copy ( &what, &seen.what, 8 );
		stock::bytes_copy ( &plain_what, &now_hit.what, 8 );

		int32_t* counts = reinterpret_cast < int32_t* > ( world::resource_add ( in, tally ) );

		counts [ 0 ]++;
		counts [ 1 ] += hit && world::world_has ( in, what, target ) ? 1 : 0;
		counts [ 2 ] += plain && world::world_has ( in, plain_what, target ) ? 1 : 0;

	}

}

void tests::prediction_hides ( world::system_context& context ) {

	const uint64_t secret = 99;

	stock::bytes_copy ( world::resource_write ( *context.in, context.in->types.random_settings ), &secret, 8 );

}

void tests::prediction_holds ( world::system_context& context ) {

	const prediction_bench& bench = *static_cast < const prediction_bench* > ( context.record->given );
	const double held [ 3 ] = { 3.0, 0.0, 0.0 };

	if ( bench.avatar.valid ( ) )
		stock::bytes_copy ( world::world_write ( *context.in, bench.avatar, context.in->types.position ), held, 24 );

}

bool tests::prediction_open ( prediction_bench& bench, const net::sim_settings* rough, double delay ) {

	world::world_start ( bench.server );
	world::world_start ( bench.client );
	prediction_types ( bench.server );
	prediction_types ( bench.client );
	bench.runner = world::types_find ( bench.server.types, "test::runner" );
	bench.target = world::types_find ( bench.server.types, "test::target" );
	bench.tally = world::types_find ( bench.server.types, "test::tally" );

	if ( bench.seed != 0 )
		stock::bytes_copy ( world::resource_add ( bench.server, bench.server.types.random_settings ), &bench.seed, 8 );

	double step = 1.0 / bench.rate;

	stock::bytes_copy ( world::resource_add ( bench.server, bench.server.types.tick ), &step, 8 );
	bench.step = 1000000000ll / bench.rate;

	const char* names [ 3 ] = { "test_move", "test_targets", "test_fire" };
	const world::system_run runs [ 3 ] = { prediction_move, prediction_targets, prediction_fire };

	for ( int32_t i = 0; i < 3; i++ ) {

		world::system_record made;

		made.name = stock::text ( names [ i ] );
		made.run = runs [ i ];
		made.given = i == 2 ? &bench.authority : nullptr;
		made.module = -1;
		world::schedule_add ( bench.server_plan, made );

		if ( i == 0 )
			world::schedule_add ( bench.client_plan, made );

	}

	net::server_settings serving;
	net::client_settings joining;
	stock::text why;

	serving.link.seed = 501;
	serving.watchers = bench.watchers;
	serving.watch_delay = bench.watch_delay;
	joining.link.seed = 502;
	joining.delay = delay;

	if ( rough ) {

		serving.simulate = true;
		serving.conditions = *rough;
		joining.simulate = true;
		joining.conditions = *rough;
		joining.conditions.seed = rough->seed + 99;

	}

	if ( !net::server_side_open ( bench.authority, bench.server, bench.server_plan, serving, nullptr, &bench.hub, why ) )
		return false;

	if ( !net::client_side_open ( bench.player, bench.client, bench.client_plan, joining, net::endpoint_address ( bench.authority.link ), &bench.hub, bench.now, why ) )
		return false;

	lathe::input idle;

	for ( int32_t i = 0; i < bench.rate * 3 && !bench.player.welcomed; i++ )
		prediction_step ( bench, idle );

	if ( !bench.player.welcomed )
		return false;

	const int32_t types [ 5 ] = { bench.server.types.position, bench.server.types.rotation, bench.server.types.net_entity, bench.server.types.net_input, bench.runner };
	int32_t owner = bench.player.slot;

	bench.avatar = world::world_create_with ( bench.server, types, 5 );
	stock::bytes_copy ( world::world_write ( bench.server, bench.avatar, bench.server.types.net_entity ) + 4, &owner, 4 );

	for ( int32_t i = 0; i < bench.rate * 3 && !net::client_side_owned ( bench.player ).valid ( ); i++ )
		prediction_step ( bench, idle );

	return net::client_side_owned ( bench.player ).valid ( );

}

void tests::prediction_step ( prediction_bench& bench, const lathe::input& given ) {

	net::server_side_tick ( bench.authority, bench.now );

	if ( bench.avatar.valid ( ) ) {

		while ( bench.positions.count ( ) <= bench.authority.tick )
			bench.positions.push ( stock::list < double > ( ) );

		double place [ 3 ] = { };

		prediction_place ( bench.server, bench.avatar, place );
		bench.positions [ static_cast < int32_t > ( bench.authority.tick ) ].clear ( );
		bench.positions [ static_cast < int32_t > ( bench.authority.tick ) ].add ( place, 3 );

	}

	if ( bench.authority.tick % bench.each == 0 )
		net::client_side_update ( bench.player, bench.now, &given );

	bench.now += bench.step;

}

world::entity tests::prediction_target ( prediction_bench& bench, double x, double z, float speed, float span ) {

	const int32_t types [ 5 ] = { bench.server.types.position, bench.server.types.rotation, bench.server.types.net_entity, bench.server.types.collider_3d, bench.target };
	world::entity made = world::world_create_with ( bench.server, types, 5 );
	const double place [ 3 ] = { x, 0.0, z };
	const float size [ 3 ] = { 1.0f, 2.0f, 1.0f };
	const float center [ 3 ] = { 0.0f, 1.0f, 0.0f };
	const float facts [ 2 ] = { speed, span };
	uint8_t* box = world::world_write ( bench.server, made, bench.server.types.collider_3d );

	stock::bytes_copy ( box + 4, size, 12 );
	stock::bytes_copy ( box + 24, center, 12 );
	stock::bytes_copy ( world::world_write ( bench.server, made, bench.server.types.position ), place, 24 );
	stock::bytes_copy ( world::world_write ( bench.server, made, bench.target ), facts, 8 );

	return made;

}

bool tests::prediction_place ( const world::world& in, world::entity which, double* out ) {

	const uint8_t* cell = which.valid ( ) ? world::world_read ( in, which, in.types.position ) : nullptr;

	if ( cell )
		stock::bytes_copy ( out, cell, 24 );

	return cell != nullptr;

}

void tests::prediction_tally ( const prediction_bench& bench, int32_t& shots, int32_t& hits, int32_t& plain ) {

	const uint8_t* cell = world::resource_read ( bench.server, bench.tally );
	int32_t counts [ 3 ] = { };

	if ( cell )
		stock::bytes_copy ( counts, cell, 12 );

	shots = counts [ 0 ];
	hits = counts [ 1 ];
	plain = counts [ 2 ];

}

lathe::input tests::prediction_shot ( prediction_bench& bench, const net::pose_sample& seen ) {

	double self [ 3 ] = { };
	lathe::input shot;

	prediction_place ( bench.client, net::client_side_owned ( bench.player ), self );
	shot.aim.x = static_cast < float > ( stock::atan2 ( seen.place [ 0 ] - self [ 0 ], seen.place [ 2 ] - self [ 2 ] ) );
	shot.buttons = 1;
	shot.pressed = 1;

	return shot;

}

int32_t tests::prediction_five_shots ( prediction_bench& bench, world::entity at ) {

	lathe::input idle;
	uint32_t net = net::ids_net ( bench.authority.replicas.ids, at );
	int32_t fired = 0;

	for ( int32_t round = 0; round < 5; round++ ) {

		for ( int32_t t = 0; t < 20; t++ )
			prediction_step ( bench, idle );

		net::pose_sample seen;

		if ( !net::interpolator_sample ( bench.player.poses, net, bench.player.view_time, seen ) )
			continue;

		prediction_step ( bench, prediction_shot ( bench, seen ) );
		fired++;

	}

	for ( int32_t t = 0; t < PREDICTION_RATE; t++ )
		prediction_step ( bench, idle );

	return fired;

}

lathe::input tests::prediction_changes ( uint32_t start, uint32_t ends, uint32_t action, bool down ) {

	lathe::input made;

	made.start_buttons = start;
	made.buttons = ends;
	made.event_count = 1;
	made.events [ 0 ].action = action;
	made.events [ 0 ].down = down ? 1u : 0u;
	made.events [ 0 ].fraction = 0.5f;
	made.events [ 0 ].aim = { 0.25f, 0.0f };

	return made;

}

void tests::late_presses_go_into_the_next_tick ( check& report ) {

	net::carried_presses late;
	lathe::input idle;
	lathe::input held;
	lathe::input next = prediction_changes ( 2, 0, 1, false );

	report.expect ( net::carrying_first ( late, 100 ) && !net::carrying_first ( late, 100 ) && net::carrying_first ( late, 98 ) && net::carrying_first ( late, 102 ) && net::carrying_first ( late, 101 ) && !net::carrying_first ( late, 98 ), "each number is taken once, in any order" );
	report.expect ( net::carrying_first ( late, 102 + CARRYING_REMEMBERED ) && !net::carrying_first ( late, 102 ) && net::carrying_first ( late, 103 ), "one from longer ago than is remembered is not taken" );
	net::carrying_add ( late, prediction_changes ( 0, 1, 0, true ), 10, 40.25 );
	net::carrying_add ( late, prediction_changes ( 1, 0, 0, false ), 11, 41.25 );
	report.expect ( net::carrying_give ( late, true, 12, next ), "a press and its release that came late are given" );
	report.expect ( next.event_count == 4 && next.pressed == 1 && next.start_buttons == 2 && next.buttons == 0, "beside what the next tick has of its own" );
	report.expect ( next.events [ 0 ].action == 0 && next.events [ 0 ].down == 1 && next.events [ 1 ].action == 0 && next.events [ 1 ].down == 0 && next.events [ 0 ].fraction == 0.0f && next.events [ 1 ].fraction == 1.0f / 65536.0f && next.events [ 0 ].aim.x == 0.25f, "first, at the start of the tick, in their order and aimed as they were" );
	report.expect ( net::carrying_seen ( late, 0.0, 70.0 ) == 40.75 && net::carrying_seen ( late, 1.0 / 65536.0, 70.0 ) == 41.75 && net::carrying_seen ( late, 0.5, 70.0 ) == 70.5, "each looks at the moment its player saw, and everything else at the tick's own" );
	report.expect ( next.events [ 2 ].action == LATHE_INPUT_NO_ACTION && next.events [ 2 ].aim.x == 0.0f && next.events [ 3 ].action == 1 && next.events [ 3 ].fraction == 0.5f, "then the tick goes on from its own aim" );
	report.expect ( !net::carrying_give ( late, true, 13, idle ) && idle.event_count == 0, "and only once" );

	net::carrying_add ( late, prediction_changes ( 0, 1, 0, true ), 20, 50.0 );
	report.expect ( net::carrying_give ( late, true, 15, idle ) && idle.start_buttons == 0 && idle.buttons == 1, "a press that goes into a command older than itself" );
	net::carrying_give ( late, true, 16, held );
	report.expect ( held.start_buttons == 1 && held.buttons == 1 && held.pressed == 0, "stays down through the others that are older" );
	held = lathe::input ( );
	net::carrying_give ( late, true, 21, held );
	report.expect ( held.start_buttons == 0 && held.buttons == 0, "until one newer than it says otherwise" );

	for ( int32_t i = 0; i < 100; i++ )
		net::carrying_add ( late, prediction_changes ( 0, 1, 0, true ), 30, 60.0 );

	int32_t given = 0;

	for ( int32_t i = 0; i < 10; i++ ) {

		held = lathe::input ( );
		net::carrying_give ( late, true, 40, held );
		given += static_cast < int32_t > ( held.event_count );

	}

	report.same ( given, CARRYING_MOST + 3, "somebody who sends a hundred late presses gets the 64 that are kept, over three ticks" );

}

void tests::prediction_kick ( world::system_context& context ) {

	world::world& in = *context.in;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.net_input, world::query_access::READ );
	world::query_add ( all, in.types.position, world::query_access::WRITE );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			if ( ( reinterpret_cast < const lathe::net_input* > ( chunk.arrays [ 0 ] ) [ r ].pressed & 1u ) != 0 )
				reinterpret_cast < double* > ( chunk.arrays [ 1 ] ) [ r * 3 + 1 ] += 0.25;

}

void tests::a_late_shot_is_judged_when_it_was_fired ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;
	world::system_record kick;
	lathe::input idle;

	kick.name = stock::text ( "test_kick" );
	kick.run = prediction_kick;
	kick.module = -1;
	world::schedule_add ( bench.server_plan, kick );
	world::schedule_add ( bench.client_plan, kick );
	rough.delay = 20000000ll;
	rough.seed = 1911;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a client connects" ) )
		return;

	world::entity target = prediction_target ( bench, -10.0, 12.0, 8.0f, 60.0f );
	uint32_t number = 0;

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, idle );

	number = net::ids_net ( bench.authority.replicas.ids, target );

	net::pose_sample seen;
	const net::seat& seat = bench.authority.seats [ bench.player.slot ];
	int64_t missing = seat.missing;
	double moment = bench.player.view_time;

	bench.authority.shots.on = true;

	if ( !report.expect ( net::interpolator_sample ( bench.player.poses, number, moment, seen ), "the player sees the target" ) )
		return;

	lathe::input shot = prediction_shot ( bench, seen );

	rough.delay = 120000000ll;
	net::endpoint_simulate ( bench.player.link, rough );
	prediction_step ( bench, shot );

	int64_t fired = bench.player.tick;

	shot.pressed = 0;
	shot.buttons = 0;

	for ( int32_t i = 0; i < PREDICTION_RATE * 2; i++ )
		prediction_step ( bench, shot );

	int32_t shots = 0;
	int32_t hits = 0;
	int32_t plain = 0;
	double places [ 2 ] [ 3 ] = { };

	prediction_tally ( bench, shots, hits, plain );
	prediction_place ( bench.server, bench.avatar, places [ 0 ] );
	prediction_place ( bench.client, net::client_side_owned ( bench.player ), places [ 1 ] );

	if ( !report.expect ( shots == 1 && bench.authority.shots.kept.count ( ) == 1, stock::writer ( ).add ( "a shot whose command comes too late is fired once: " ).number ( shots ).get ( ) ) )
		return;

	const net::shot& ruled = bench.authority.shots.kept [ 0 ];

	report.expect ( seat.missing > missing && ruled.tick > fired, stock::writer ( ).add ( "in a tick after the player's own: " ).number ( ruled.tick - fired ).get ( ) );
	report.expect ( stock::abs ( ruled.seen - moment ) < 0.001 && !ruled.limited, stock::writer ( ).add ( "at the moment the player saw when it was fired: " ).fixed ( ruled.seen - moment, 3 ).add ( " ticks off" ).get ( ) );
	report.expect ( hits == 1 && plain == 0, "so it hits a target that has run on since" );
	report.expect ( places [ 0 ] [ 1 ] == 0.25 && stock::abs ( places [ 1 ] [ 1 ] - 0.25 ) < 0.001 && bench.player.corrections > 0, "and the player, who had guessed it earlier, is put right and does not fire again" );

	const int64_t history = bench.authority.settings.history;
	net::input_ring forged;
	net::input_command one;
	stock::pack_writer out;

	net::inputs_start ( forged );
	one.given = prediction_changes ( 0, 1, 0, true );
	one.tick = bench.authority.tick - 10;
	one.jumped = -500;
	one.view_tick = one.tick - 90;
	net::inputs_put ( forged, one );
	net::inputs_write ( out, 0, 0, forged, one.tick, 1 );
	net::endpoint_simulate ( bench.player.link, net::sim_settings ( ) );

	for ( int32_t i = 0; i < 3; i++ )
		net::endpoint_send ( bench.player.link, 0, net::channel::UNRELIABLE, out.bytes.data ( ), out.bytes.count ( ) );

	for ( int32_t i = 0; i < 20; i++ )
		prediction_step ( bench, shot );

	prediction_tally ( bench, shots, hits, plain );

	if ( !report.expect ( shots == 2, stock::writer ( ).add ( "a changed client that sends one late shot three times fires once: " ).number ( shots - 1 ).get ( ) ) )
		return;

	const net::shot& claimed = bench.authority.shots.kept [ 1 ];
	double oldest = static_cast < double > ( claimed.tick - 1 ) - static_cast < double > ( history ) * PREDICTION_RATE / 1.0e9;

	report.expect ( claimed.limited && stock::abs ( claimed.seen - oldest ) < 0.001, "and one that claims to have seen what was there a second and a half ago is held to the rewind limit, counted from the tick that fires it" );

}

void tests::inputs_carry_repeats_and_views ( check& report ) {

	net::input_ring ring;
	stock::pack_writer out;

	net::inputs_start ( ring );

	for ( int64_t t = 100; t < 110; t++ ) {

		net::input_command one;

		one.tick = t;
		one.given.buttons = static_cast < uint32_t > ( t );
		one.given.start_buttons = static_cast < uint32_t > ( t );
		one.view_tick = t - 7;
		one.view_fraction = 0x8000;

		if ( t == 108 ) {

			one.given.axes [ 0 ] = 1.0f;
			one.given.axes [ 1 ] = -1.0f;
			one.given.axes [ 3 ] = 0.25f;

		}

		if ( t != 107 )
			net::inputs_put ( ring, one );

	}

	net::inputs_write ( out, 55, 0xF0F0F0F0u, ring, 109, 4 );

	stock::pack_reader in ( out.bytes.data ( ), out.bytes.count ( ) );
	net::input_message read;

	report.expect ( net::inputs_read ( in, read ), "an input message reads back" );
	report.expect ( read.snapshot == 55 && read.snapshot_bits == 0xF0F0F0F0u, "with the snapshot acknowledgment riding along" );
	report.expect ( read.commands.count ( ) == 3 && read.commands [ 0 ].tick == 106 && read.commands [ 2 ].tick == 109, "the newest command and the ones before it, oldest first, minus the one never made" );
	report.expect ( read.commands [ 2 ].given.buttons == 109 && read.commands [ 2 ].view_tick == 102 && net::inputs_fraction ( read.commands [ 2 ].view_fraction ) == 0.5, "each with its input and the moment the player was looking at" );

	const float* pushed = read.commands [ 1 ].given.axes;

	report.expect ( pushed [ 0 ] == 1.0f && pushed [ 1 ] == -1.0f && pushed [ 2 ] == 0.0f && read.commands [ 2 ].given.axes [ 0 ] == 0.0f, "a gas pedal all the way down and one let go arrive as such" );
	report.close ( pushed [ 3 ], 0.25, 1.0 / 65534.0, "and one a quarter down to half of one part in 32767" );
	report.expect ( !net::inputs_at ( ring, 107 ) && net::inputs_at ( ring, 108 ) && !net::inputs_at ( ring, 108 + INPUTS_RING ), "the ring answers only for the ticks it holds" );

	out.bytes [ 1 ] = 0xFF;
	out.bytes [ 2 ] = 0xFF;
	out.bytes [ 3 ] = 0xFF;
	out.bytes [ 4 ] = 0xFF;
	out.bytes [ 5 ] = 0xFF;
	out.bytes [ 6 ] = 0x7F;

	stock::pack_reader broken ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( !net::inputs_read ( broken, read ), "a damaged message is refused" );

}

void tests::predicted_player_tracks_the_server ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 100000000ll;
	rough.jitter = 10000000ll;
	rough.loss = 0.02f;
	rough.seed = 404;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a server and a predicting client connect through 100 ms each way" ) )
		return;

	lathe::input given;
	double worst_steady = 0.0;
	int64_t steady_corrections = 0;

	for ( int32_t t = 0; t < PREDICTION_RATE * 6; t++ ) {

		given.move = { t < PREDICTION_RATE * 2 ? 0.0f : t < PREDICTION_RATE * 4 ? 0.7f : -0.7f, 1.0f };

		int64_t before = bench.player.corrections;

		prediction_step ( bench, given );

		bool steady = ( t > PREDICTION_RATE && t < PREDICTION_RATE * 2 - 10 ) || ( t > PREDICTION_RATE * 2 + 40 && t < PREDICTION_RATE * 4 - 10 );

		if ( steady && bench.player.corrections > before ) {

			steady_corrections++;
			worst_steady = stock::max ( worst_steady, bench.player.correction_last );

		}

	}

	double moved [ 3 ] = { };

	prediction_place ( bench.server, bench.avatar, moved );

	given = lathe::input ( );

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ )
		prediction_step ( bench, given );

	double server [ 3 ] = { };
	double client [ 3 ] = { };
	double apart = 0.0;

	prediction_place ( bench.server, bench.avatar, server );
	prediction_place ( bench.client, net::client_side_owned ( bench.player ), client );

	for ( int32_t k = 0; k < 3; k++ )
		apart += ( server [ k ] - client [ k ] ) * ( server [ k ] - client [ k ] );

	apart = stock::sqrt ( apart );

	stock::writer note;

	note.add ( "  100 ms each way, 10 ms jitter, 2% loss: the predicted player ends " ).fixed ( apart * 1000.0, 3 ).add ( " mm from the server's; " ).number ( steady_corrections ).add ( " corrections while running steadily, the largest " ).fixed ( worst_steady * 100.0, 2 ).add ( " cm; " ).number ( bench.player.corrections ).add ( " in all; inputs arrive " ).number ( bench.player.slack ).add ( " ticks early\n" );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( moved [ 2 ] > 20.0, stock::text ( stock::writer ( ).add ( "the player ran forward " ).fixed ( moved [ 2 ], 2 ).add ( " m; client tick " ).number ( bench.player.tick ).add ( " server tick " ).number ( bench.authority.tick ).add ( " problem " ).add ( bench.player.problem ).add ( " / " ).add ( bench.authority.problem ).add ( " applied " ).number ( bench.authority.seats [ 0 ].applied ).add ( " missing " ).number ( bench.authority.seats [ 0 ].missing ).add ( " newest " ).number ( bench.authority.seats [ 0 ].newest ).add ( " resyncs " ).number ( bench.player.resyncs ).add ( " snapshot tick " ).number ( bench.player.snapshot_tick ).add ( " ack " ).number ( bench.player.replicas.input_ack ).add ( " snaps " ).number ( bench.player.replicas.snapshots ).get ( ) ).get ( ) );
	report.expect ( apart < 0.005, stock::text ( stock::writer ( ).add ( "and the predicted player ends within 5 mm of the server's: " ).fixed ( apart * 1000.0, 3 ).add ( " mm" ).get ( ) ).get ( ) );
	report.expect ( worst_steady <= 0.05, stock::text ( stock::writer ( ).add ( "no correction larger than 5 cm while running steadily: " ).number ( steady_corrections ).add ( " corrections, the largest " ).fixed ( worst_steady * 100.0, 2 ).add ( " cm" ).get ( ) ).get ( ) );
	report.expect ( bench.player.slack_known && bench.player.slack >= 0, stock::text ( stock::writer ( ).add ( "the client runs ahead so its input reaches the server in time: " ).number ( bench.player.slack ).add ( " ticks early" ).get ( ) ).get ( ) );
	report.same ( bench.player.snaps, 0, "and never had to snap" );

}

void tests::a_player_the_server_holds_in_place_stays_there ( check& report ) {

	prediction_bench bench;
	world::system_record held;
	lathe::input given;
	double farthest = 0.0;

	held.name = stock::text ( "test_holds" );
	held.run = prediction_holds;
	held.given = &bench;
	held.when = world::phase::AFTER_TICK;
	held.module = -1;
	world::schedule_add ( bench.server_plan, held );

	if ( !report.expect ( prediction_open ( bench, nullptr, 2.0 ), "the player joins" ) )
		return;

	given.move.x = 1.0f;

	for ( int32_t i = 0; i < PREDICTION_RATE * 3; i++ ) {

		double seen [ 3 ] = { };

		prediction_step ( bench, given );
		prediction_place ( bench.client, net::client_side_owned ( bench.player ), seen );
		farthest = i < PREDICTION_RATE ? 0.0 : stock::max ( farthest, stock::abs ( seen [ 0 ] - 3.0 ) );

	}

	double ahead = static_cast < double > ( bench.player.tick - bench.player.snapshot_tick ) * PREDICTION_SPEED / PREDICTION_RATE;

	report.expect ( farthest > 0.0 && farthest <= ahead + 0.01, stock::writer ( ).add ( "a player who walks against a server that holds them is never drawn further off than the ticks they are ahead: " ).fixed ( farthest, 3 ).add ( " of " ).fixed ( ahead, 3 ).add ( " m" ).get ( ) );

}

void tests::interpolation_draws_others_at_a_delay ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 40000000ll;
	rough.jitter = 5000000ll;
	rough.seed = 505;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a server and a client connect" ) )
		return;

	world::entity mover = prediction_target ( bench, 0.0, 10.0, 4.0f, 1000.0f );
	stock::list < double > path;
	lathe::input idle;

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ ) {

		prediction_step ( bench, idle );

		double place [ 3 ] = { };

		prediction_place ( bench.server, mover, place );

		while ( path.count ( ) <= bench.authority.tick )
			path.push ( 0.0 );

		path [ static_cast < int32_t > ( bench.authority.tick ) ] = place [ 0 ];

	}

	uint32_t net = net::ids_net ( bench.authority.replicas.ids, mover );
	world::entity there = net::ids_local ( bench.player.replicas.ids, net );
	double worst = 0.0;
	int32_t looks = 0;

	for ( int32_t k = 0; k < 8; k++ ) {

		double part = k / 8.0;
		double time = bench.player.view_time + part;

		net::client_side_view_begin ( bench.player, part );

		double drawn [ 3 ] = { };

		prediction_place ( bench.client, there, drawn );
		net::client_side_view_end ( bench.player );

		int32_t low = static_cast < int32_t > ( time );

		if ( low + 1 >= path.count ( ) || low < 1 )
			continue;

		double wanted = path [ low ] + ( path [ low + 1 ] - path [ low ] ) * ( time - low );

		worst = stock::max ( worst, stock::abs ( drawn [ 0 ] - wanted ) );
		looks++;

	}

	double behind = static_cast < double > ( bench.authority.tick ) - bench.player.view_time;

	report.expect ( looks == 8 && worst < 0.002, stock::text ( stock::writer ( ).add ( "between ticks the other entity is drawn where the server had it at that moment, within 2 mm: " ).fixed ( worst * 1000.0, 3 ).add ( " mm" ).get ( ) ).get ( ) );
	report.expect ( behind > 2.0 && behind < 12.0, stock::text ( stock::writer ( ).add ( "about two snapshots plus the trip behind the server: " ).fixed ( behind, 1 ).add ( " ticks" ).get ( ) ).get ( ) );

	double tick_place [ 3 ] = { };

	prediction_place ( bench.client, there, tick_place );
	report.expect ( stock::abs ( tick_place [ 0 ] - path [ static_cast < int32_t > ( bench.player.replicas.server_tick ) ] ) < 0.001, "and after drawing it is back at the newest state the tick uses" );

}

void tests::a_lost_snapshot_does_not_stop_others ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 40000000ll;
	rough.loss = 0.05f;
	rough.seed = 808;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a server and a client connect" ) )
		return;

	world::entity mover = prediction_target ( bench, 0.0, 10.0, 4.0f, 1000.0f );

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ )
		prediction_step ( bench, lathe::input ( ) );

	world::entity there = net::ids_local ( bench.player.replicas.ids, net::ids_net ( bench.authority.replicas.ids, mover ) );
	double worst = 0.0;
	int32_t unknown = 0;

	for ( int32_t t = 0; t < PREDICTION_RATE * 10; t++ ) {

		prediction_step ( bench, lathe::input ( ) );

		double real [ 3 ] = { };
		double drawn [ 3 ] = { };

		prediction_place ( bench.server, mover, real );
		net::client_side_view_begin ( bench.player, 0.0 );
		prediction_place ( bench.client, there, drawn );
		net::client_side_view_end ( bench.player );

		double wanted = real [ 0 ] - 4.0 * ( static_cast < double > ( bench.authority.tick ) - bench.player.view_time ) / PREDICTION_RATE;

		if ( bench.player.view_time > static_cast < double > ( bench.player.snapshot_tick ) + 0.01 ) {

			unknown++;

			continue;

		}

		worst = stock::max ( worst, stock::abs ( drawn [ 0 ] - wanted ) );

	}

	report.expect ( worst < 0.002, stock::writer ( ).add ( "with one packet in twenty lost, an entity moving at a steady 4 m/s is drawn where it was for ten seconds, within 2 mm: " ).fixed ( worst * 1000.0, 3 ).add ( " mm" ).get ( ) );
	report.expect ( unknown < 10, stock::writer ( ).add ( "but for the ticks after two or more snapshots lost in a row, when nothing newer is known: " ).number ( unknown ).add ( " of 640" ).get ( ) );

}

void tests::lag_compensation_lands_the_hit_the_client_saw ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 100000000ll;
	rough.jitter = 10000000ll;
	rough.loss = 0.02f;
	rough.seed = 606;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a server and a client connect through 100 ms each way" ) )
		return;

	world::entity runner = prediction_target ( bench, -6.0, 12.0, 8.0f, 6.0f );
	lathe::input idle;

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ )
		prediction_step ( bench, idle );

	int32_t fired = prediction_five_shots ( bench, runner );

	int32_t shots = 0;
	int32_t hits = 0;
	int32_t plain = 0;

	prediction_tally ( bench, shots, hits, plain );
	stock::writer note;

	note.add ( "  a target running 8 m/s, 100 ms each way: " ).number ( hits ).add ( " of " ).number ( fired ).add ( " shots hit with rewinding, " ).number ( plain ).add ( " would have without\n" );
	os::console_write ( note.get ( ), note.size ( ) );
	report.same ( shots, fired, "every shot the client fired reached the server" );
	report.same ( hits, fired, "and each hit the target where the client saw it" );
	report.expect ( plain < fired, stock::text ( stock::writer ( ).add ( "where a ray at the server's present would have missed " ).number ( fired - plain ).add ( " of them" ).get ( ) ).get ( ) );

}

void tests::lag_compensation_refuses_views_older_than_the_history ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 30000000ll;
	rough.seed = 707;

	if ( !report.expect ( prediction_open ( bench, &rough, 30.0 ), "a client drawing others 30 snapshots late connects" ) )
		return;

	world::entity runner = prediction_target ( bench, -6.0, 12.0, 8.0f, 6.0f );
	lathe::input idle;

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ )
		prediction_step ( bench, idle );

	int32_t fired = prediction_five_shots ( bench, runner );

	int32_t shots = 0;
	int32_t hits = 0;
	int32_t plain = 0;

	prediction_tally ( bench, shots, hits, plain );
	report.expect ( shots == fired && fired == 5, "the five shots reached the server" );
	report.same ( hits, 0, "but a view older than the 300 ms kept is not rewound to, so shots at where the target no longer is miss" );
	report.expect ( bench.authority.history.clamped.load ( ) >= fired, "each one was held to the oldest moment kept" );

}

int32_t tests::prediction_stalls ( prediction_bench& bench, double seconds ) {

	int32_t stalls = 0;

	for ( int32_t t = 0; t < static_cast < int32_t > ( seconds * PREDICTION_RATE ); t++ ) {

		prediction_step ( bench, lathe::input ( ) );
		stalls += bench.player.view_time + 1.0 > static_cast < double > ( bench.player.snapshot_tick ) + 0.1 ? 1 : 0;

	}

	return stalls;

}

void tests::arrivals_cover_all_but_one_gap_in_two_hundred ( check& report ) {

	net::arrivals seen;

	report.same ( net::arrivals_cover ( seen ), 0, "nothing has arrived, so there is nothing to cover" );

	for ( int32_t i = 0; i < 600; i++ )
		net::arrivals_take ( seen, 1, 0.0 );

	for ( int32_t i = 0; i < 3; i++ )
		net::arrivals_take ( seen, 4, 0.0 );

	report.same ( net::arrivals_cover ( seen ), 1, "3 gaps of 4 ticks among 603 are fewer than one in 200" );
	net::arrivals_take ( seen, 4, 0.0 );
	report.same ( net::arrivals_cover ( seen ), 4, "4 among 604 are more, so 4 ticks are covered" );

	for ( int32_t i = 0; i < 64 * 60; i++ )
		net::arrivals_take ( seen, 1, 1.0 / 64.0 );

	report.same ( net::arrivals_cover ( seen ), 1, "and a minute without another forgets them" );

}

void tests::an_uneven_connection_is_drawn_later_and_stalls_less ( check& report ) {

	net::sim_settings rough;
	int32_t stalls [ 2 ] = { };

	rough.delay = 40000000ll;
	rough.loss = 0.05f;
	rough.seed = 808;

	for ( int32_t i = 0; i < 2; i++ ) {

		prediction_bench bench;

		if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a server and a client connect" ) )
			return;

		bench.player.settings.delay_most = i * 0.15;
		prediction_stalls ( bench, 10.0 );
		stalls [ i ] = prediction_stalls ( bench, 20.0 );
		report.expect ( i == 0 ? bench.player.behind == 2.0 : bench.player.behind == 3.0, stock::writer ( ).add ( i == 0 ? "held to the project's 2 snapshots, others are drawn that far behind: " : "left to follow the connection, they are drawn a snapshot later, which covers one lost: " ).fixed ( bench.player.behind, 2 ).add ( " ticks" ).get ( ) );

	}

	report.expect ( stalls [ 0 ] > 40 && stalls [ 1 ] < 15, stock::writer ( ).add ( "with one packet in twenty lost, others stand still for " ).number ( stalls [ 1 ] ).add ( " ticks of 1280 instead of " ).number ( stalls [ 0 ] ).get ( ) );

}

void tests::a_chosen_delay_is_kept_and_shots_answer_it ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 30000000ll;
	rough.jitter = 5000000ll;
	rough.seed = 909;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a server and a client connect" ) )
		return;

	world::entity runner = prediction_target ( bench, -6.0, 12.0, 8.0f, 6.0f );

	bench.player.settings.delay_most = 0.15;
	bench.player.settings.delay_chosen = 0.1;
	prediction_stalls ( bench, 4.0 );

	const uint8_t* told = world::resource_read ( bench.client, bench.client.types.network );

	report.expect ( told && stock::abs ( reinterpret_cast < const lathe::network* > ( told )->delay - 0.1f ) < 0.0001f, "a player who chose 100 ms sees others 100 ms behind the newest snapshot, and the game is told so" );

	int32_t fired = prediction_five_shots ( bench, runner );
	int32_t shots = 0;
	int32_t hits = 0;
	int32_t plain = 0;

	prediction_tally ( bench, shots, hits, plain );
	report.expect ( fired == 5 && hits == fired, stock::writer ( ).add ( "shots at a target running 8 m/s hit where that player saw it: " ).number ( hits ).add ( " of " ).number ( fired ).get ( ) );

	bench.player.settings.delay_chosen = 1.0;
	prediction_stalls ( bench, 4.0 );
	report.expect ( stock::abs ( bench.player.behind - 0.15 * PREDICTION_RATE ) < 0.0001, "a choice past the project's 150 ms is held to it" );

	bench.player.settings.delay_chosen = 0.001;
	prediction_stalls ( bench, 4.0 );
	report.expect ( bench.player.behind == 2.0, "and one below its two snapshots to those" );

}

void tests::corrections_fade_without_a_jump ( check& report ) {

	prediction_bench bench;

	if ( !report.expect ( prediction_open ( bench, nullptr, 2.0 ), "a client connects" ) )
		return;

	world::entity owned = net::client_side_owned ( bench.player );
	int64_t first = bench.player.tick;
	double drawn [ 9 ] = { };
	double most = 0.0;

	bench.player.settings.settle = 0.0625;
	bench.player.offset [ 0 ] = 0.4;

	for ( int32_t i = 0; i < 9; i++ ) {

		while ( bench.player.tick < first + i / 2 )
			prediction_step ( bench, lathe::input ( ) );

		double held [ 3 ] = { };
		double place [ 3 ] = { };

		prediction_place ( bench.client, owned, held );
		net::client_side_view_begin ( bench.player, i % 2 * 0.5 );
		prediction_place ( bench.client, owned, place );
		net::client_side_view_end ( bench.player );
		drawn [ i ] = place [ 0 ] - held [ 0 ];
		most = i > 0 ? stock::max ( most, drawn [ i - 1 ] - drawn [ i ] ) : 0.0;

	}

	report.expect ( stock::abs ( drawn [ 0 ] - 0.4 ) < 1.0e-9 && stock::abs ( drawn [ 8 ] - 0.2 ) < 1.0e-9, "a correction of 40 cm is drawn as 20 cm after the 62.5 ms it is set to halve in, four ticks of 1/64 s" );
	report.expect ( most < 0.034, "and every half tick takes the same small share of it, 3.4 cm at first" );

}

void tests::server_holds_a_view_from_the_future_to_its_present ( check& report ) {

	prediction_bench bench;

	if ( !report.expect ( prediction_open ( bench, nullptr, 2.0 ), "a client connects" ) )
		return;

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, lathe::input ( ) );

	net::seat& seat = bench.authority.seats [ bench.player.slot ];
	net::input_ring forged;
	net::input_command one;
	stock::pack_writer out;

	report.expect ( seat.early_views == 0 && seat.viewing && seat.view_tick < bench.authority.tick, "an honest client looks at the past" );
	net::inputs_start ( forged );
	one.tick = bench.player.tick + 8;
	one.view_tick = one.tick;
	net::inputs_put ( forged, one );
	net::inputs_write ( out, 0, 0, forged, one.tick, 1 );
	net::endpoint_send ( bench.player.link, 0, net::channel::UNRELIABLE, out.bytes.data ( ), out.bytes.count ( ) );

	while ( bench.authority.tick < one.tick )
		prediction_step ( bench, lathe::input ( ) );

	report.expect ( seat.early_views == 1 && seat.view_tick == one.tick - 1 && seat.view_fraction == 0.0, "one that claims to see a tick that has not run is held to the last one that has, and counted" );

}

void tests::a_client_draws_from_the_seed_the_server_started_with ( check& report ) {

	prediction_bench bench;
	world::system_record hides;
	lathe::random_settings server;
	lathe::random_settings client;

	hides.name = stock::text ( "test_hides" );
	hides.run = prediction_hides;
	hides.module = -1;
	world::schedule_add ( bench.server_plan, hides );
	bench.seed = 0xFEDCBA9876543210ull;

	if ( !report.expect ( prediction_open ( bench, nullptr, 2.0 ), "a client connects" ) )
		return;

	world::cells_resource ( bench.server, bench.server.types.random_settings, server );
	world::cells_resource ( bench.client, bench.client.types.random_settings, client );
	report.expect ( client.seed == bench.seed, "it takes over the seed the server's game started with" );
	report.expect ( server.seed == 99, "and is not told the one a system of the server set since" );

}

void tests::every_tick_rate_holds_over_an_uneven_connection ( check& report ) {

	const int32_t rates [ 5 ] = { 20, 64, 128, 500, 1000 };
	int64_t late = 0;

	for ( int32_t at = 0; at < 15; at++ ) {

		int32_t rate = rates [ at / 3 ];
		prediction_bench bench;
		net::sim_settings rough;
		lathe::input given;

		late = at % 3 == 0 ? 0 : late;
		bench.rate = rate;
		bench.each = stock::max ( rate / 250, 1 );
		rough.delay = 80000000ll;
		rough.jitter = 10000000ll;
		rough.loss = 0.02f;
		rough.seed = static_cast < uint64_t > ( 1911 + at % 3 );

		if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), stock::writer ( ).add ( "a player joins at " ).number ( rate ).add ( " ticks a second" ).get ( ) ) )
			return;

		given.move = { 0.6f, 0.8f };

		for ( int32_t i = 0; i < rate * 2; i++ )
			prediction_step ( bench, given );

		const net::seat& seat = bench.authority.seats [ bench.player.slot ];
		int64_t missing = seat.missing;
		int64_t resyncs = bench.player.resyncs;
		int64_t corrections = bench.player.corrections;

		for ( int32_t i = 0; i < rate * 5; i++ ) {

			given.move.x = i / ( rate / 2 ) % 2 == 0 ? 0.6f : -0.6f;
			prediction_step ( bench, given );

		}

		late += seat.missing - missing;

		stock::writer said;

		said.add ( "at " ).number ( rate ).add ( " ticks a second " ).number ( late ).add ( " inputs came late in " ).number ( at % 3 * 5 + 5 ).add ( " seconds of up to three games, " ).number ( bench.player.resyncs - resyncs ).add ( " jumps, " ).number ( bench.player.corrections - corrections ).add ( " corrections, " ).number ( bench.player.tick - bench.authority.tick ).add ( " ticks ahead" );
		report.expect ( late <= rate * 3 / 20 && bench.player.resyncs == resyncs, said.get ( ) );

	}

}

void tests::client_refuses_a_server_with_other_game_code ( check& report ) {

	prediction_bench bench;
	stock::text why;
	world::type_record extra;
	int32_t id = TYPES_NONE;

	world::world_start ( bench.server );
	world::world_start ( bench.client );

	double step = 1.0 / PREDICTION_RATE;

	stock::bytes_copy ( world::resource_add ( bench.server, bench.server.types.tick ), &step, 8 );
	extra.name = stock::text ( "test::only_here" );
	extra.size = 4;
	extra.align = 4;
	extra.replicated = true;
	extra.fields.push ( world::field_make ( "value", world::field_kind::INT32, 0 ) );
	world::types_add ( bench.server.types, extra, id, why );

	net::server_settings serving;
	net::client_settings joining;

	report.expect ( net::server_side_open ( bench.authority, bench.server, bench.server_plan, serving, nullptr, &bench.hub, why ), "the server opens" );
	report.expect ( net::client_side_open ( bench.player, bench.client, bench.client_plan, joining, net::endpoint_address ( bench.authority.link ), &bench.hub, bench.now, why ), "the client asks to join" );

	for ( int32_t i = 0; i < 40; i++ ) {

		net::server_side_tick ( bench.authority, bench.now );
		net::client_side_update ( bench.player, bench.now, nullptr );
		bench.now += 15625000ll;

	}

	report.expect ( bench.player.refused && !bench.player.welcomed && bench.player.problem.find ( "other game code" ) >= 0, "a client whose replicated types differ is told why and joins nothing" );

	world::world empty;
	world::schedule nothing;
	net::server_side unready;

	world::world_start ( empty );
	report.expect ( !net::server_side_open ( unready, empty, nothing, serving, nullptr, &bench.hub, why ) && why.find ( "tick" ) >= 0, "a server will not start without a tick rate to run at" );

}

void tests::prediction_tests ( suite& into ) {

	into.add ( "inputs_carry_repeats_and_views", inputs_carry_repeats_and_views );
	into.add ( "late_presses_go_into_the_next_tick", late_presses_go_into_the_next_tick );
	into.add ( "a_late_shot_is_judged_when_it_was_fired", a_late_shot_is_judged_when_it_was_fired );
	into.add ( "predicted_player_tracks_the_server", predicted_player_tracks_the_server );
	into.add ( "a_player_the_server_holds_in_place_stays_there", a_player_the_server_holds_in_place_stays_there );
	into.add ( "interpolation_draws_others_at_a_delay", interpolation_draws_others_at_a_delay );
	into.add ( "a_lost_snapshot_does_not_stop_others", a_lost_snapshot_does_not_stop_others );
	into.add ( "lag_compensation_lands_the_hit_the_client_saw", lag_compensation_lands_the_hit_the_client_saw );
	into.add ( "lag_compensation_refuses_views_older_than_the_history", lag_compensation_refuses_views_older_than_the_history );
	into.add ( "arrivals_cover_all_but_one_gap_in_two_hundred", arrivals_cover_all_but_one_gap_in_two_hundred );
	into.add ( "an_uneven_connection_is_drawn_later_and_stalls_less", an_uneven_connection_is_drawn_later_and_stalls_less );
	into.add ( "a_chosen_delay_is_kept_and_shots_answer_it", a_chosen_delay_is_kept_and_shots_answer_it );
	into.add ( "corrections_fade_without_a_jump", corrections_fade_without_a_jump );
	into.add ( "server_holds_a_view_from_the_future_to_its_present", server_holds_a_view_from_the_future_to_its_present );
	into.add ( "a_client_draws_from_the_seed_the_server_started_with", a_client_draws_from_the_seed_the_server_started_with );
	into.add ( "every_tick_rate_holds_over_an_uneven_connection", every_tick_rate_holds_over_an_uneven_connection );
	into.add ( "client_refuses_a_server_with_other_game_code", client_refuses_a_server_with_other_game_code );

}