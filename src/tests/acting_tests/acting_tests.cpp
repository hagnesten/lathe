#include "tests/acting_tests/acting_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "net/replication/figures/figures.h"
#include "play/animating/animating.h"
#include "play/hitting/hitting.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::acting_open ( check& report, acting_bench& bench, const net::sim_settings* rough ) {

	const double place [ 3 ] = { 0.0, 0.0, ACTING_FAR };
	world::system_record fire;

	if ( !animator_shelf ( report, animator_test_machine, bench.root ) )
		return false;

	play::animating_add ( bench.duel.server_plan );
	fire.name = stock::text ( "acting_server_fire" );
	fire.run = acting_server_fire;
	fire.given = &bench;
	fire.module = -1;
	world::schedule_add ( bench.duel.server_plan, fire );
	fire.name = stock::text ( "acting_client_fire" );
	fire.run = acting_client_fire;
	world::schedule_add ( bench.duel.client_plan, fire );

	if ( !report.expect ( prediction_open ( bench.duel, rough, 2.0 ), "a server and a client connect" ) )
		return false;

	bench.hero = animator_hero ( bench.duel.server, place, true, nullptr );
	world::world_add ( bench.duel.server, bench.hero, bench.duel.server.types.net_entity );

	int32_t nobody = -1;

	stock::bytes_copy ( world::world_write ( bench.duel.server, bench.hero, bench.duel.server.types.net_entity ) + 4, &nobody, 4 );

	return true;

}

void tests::acting_close ( acting_bench& bench ) {

	animation::shelf_close ( );

	if ( !bench.root.empty ( ) )
		os::folder_remove_tree ( bench.root );

}

lathe::part_ray tests::acting_ray ( const world::world& in, world::entity shooter ) {

	const lathe::net_input* given = reinterpret_cast < const lathe::net_input* > ( world::world_read ( in, shooter, in.types.net_input ) );
	lathe::part_ray made;
	double place [ 3 ] = { };

	prediction_place ( in, shooter, place );
	stock::bytes_copy ( &made.seer, &shooter, 8 );
	made.ignore = made.seer;
	made.from = { static_cast < float > ( place [ 0 ] ), static_cast < float > ( place [ 1 ] ) + ACTING_KNEE, static_cast < float > ( place [ 2 ] ) };
	made.direction = { stock::sin ( given->aim.x ), 0.0f, stock::cos ( given->aim.x ) };
	made.distance = 100.0f;
	made.seen = true;

	return made;

}

void tests::acting_server_fire ( world::system_context& context ) {

	acting_bench& bench = *static_cast < acting_bench* > ( context.record->given );
	world::world& in = *context.in;
	const uint8_t* given = bench.duel.avatar.valid ( ) ? world::world_read ( in, bench.duel.avatar, in.types.net_input ) : nullptr;

	if ( !given || ( reinterpret_cast < const lathe::net_input* > ( given )->pressed & 1u ) == 0 )
		return;

	lathe::part_ray ray = acting_ray ( in, bench.duel.avatar );
	lathe::part_hit found;

	net::server_side_parts_given ( &bench.duel.authority, in, ray, found );
	bench.ruled.push ( found );
	play::hitting_parts ( in, ray, found );
	bench.plain.push ( found );

}

void tests::acting_client_fire ( world::system_context& context ) {

	acting_bench& bench = *static_cast < acting_bench* > ( context.record->given );
	world::world& in = *context.in;
	world::entity shooter = net::client_side_owned ( bench.duel.player );
	const uint8_t* given = shooter.valid ( ) ? world::world_read ( in, shooter, in.types.net_input ) : nullptr;

	if ( !given || bench.duel.player.events.muted || ( reinterpret_cast < const lathe::net_input* > ( given )->pressed & 1u ) == 0 )
		return;

	lathe::part_hit found;

	net::client_side_parts_given ( &bench.duel.player, in, acting_ray ( in, shooter ), found );
	bench.seen.push ( found );

}

void tests::a_steady_walk_is_sent_once_a_second ( check& report ) {

	acting_bench bench;
	net::sim_settings rough;
	lathe::input idle;

	rough.delay = 40000000ll;
	rough.jitter = 10000000ll;
	rough.loss = 0.1f;
	rough.seed = 811;

	if ( !acting_open ( report, bench, &rough ) ) {

		acting_close ( bench );

		return;

	}

	int64_t last = -1;
	int32_t sent = 0;
	int32_t wrong = 0;
	int32_t compared = 0;
	stock::list < play::character_work > truth;

	for ( int32_t t = 0; t < PREDICTION_RATE * 6; t++ ) {

		if ( t == PREDICTION_RATE ) {

			animation::animator_input input;

			play::characters_input_read ( bench.duel.server, world::world_read ( bench.duel.server, bench.hero, bench.duel.server.types.animator_3d ), input );
			animation::animators_value_set ( input, animation::machines_key ( "speed" ), 1.4f );
			play::characters_input_write ( bench.duel.server, bench.hero, input );

		}

		prediction_step ( bench.duel, idle );
		truth.resize ( static_cast < int32_t > ( bench.duel.authority.tick ) + 1 );
		play::characters_work_read ( bench.duel.server, bench.hero, truth.back ( ) );

		const net::publisher& replicas = bench.duel.authority.replicas;

		for ( const net::published& one : replicas.entities ) {

			if ( !one.alive || !( one.local == bench.hero ) || one.history.empty ( ) )
				continue;

			int64_t tick = one.history.back ( ).state.acting.tick;

			sent += t >= PREDICTION_RATE * 2 && tick != last ? 1 : 0;
			last = tick;

		}

		net::mirrored* there = net::mirror_find ( bench.duel.player.replicas, net::ids_net ( replicas.ids, bench.hero ), false );
		int64_t shown = static_cast < int64_t > ( bench.duel.player.view_time );
		play::character_work drawn;

		if ( t < PREDICTION_RATE || !there || shown < 0 || shown >= truth.count ( ) || !net::client_side_figure ( bench.duel.player, *there, static_cast < double > ( shown ), drawn ) )
			continue;

		compared++;
		drawn.made = truth [ static_cast < int32_t > ( shown ) ].made;
		drawn.model = truth [ static_cast < int32_t > ( shown ) ].model;
		wrong += net::figures_close ( drawn, truth [ static_cast < int32_t > ( shown ) ] ) ? 0 : 1;

	}

	report.expect ( sent >= 3 && sent <= 5, stock::text ( stock::writer ( ).add ( "four seconds of walking are sent as one state a second: " ).number ( sent ).get ( ) ).get ( ) );
	report.expect ( compared > PREDICTION_RATE * 4, stock::text ( stock::writer ( ).add ( "the walker is drawn on the other computer on " ).number ( compared ).add ( " ticks" ).get ( ) ).get ( ) );
	report.expect ( wrong <= PREDICTION_RATE / 4, stock::text ( stock::writer ( ).add ( "and does there what it did on the server, but for the moments a lost packet held back: " ).number ( wrong ).add ( " ticks differ" ).get ( ) ).get ( ) );
	acting_close ( bench );

}

void tests::a_shot_hits_the_part_the_shooter_saw ( check& report ) {

	acting_bench bench;
	net::sim_settings rough;
	lathe::input idle;

	rough.delay = 100000000ll;
	rough.jitter = 10000000ll;
	rough.seed = 812;

	if ( !acting_open ( report, bench, &rough ) ) {

		acting_close ( bench );

		return;

	}

	animation::animator_input input;

	play::characters_input_read ( bench.duel.server, world::world_read ( bench.duel.server, bench.hero, bench.duel.server.types.animator_3d ), input );
	animation::animators_value_set ( input, animation::machines_key ( "speed" ), 4.0f );
	play::characters_input_write ( bench.duel.server, bench.hero, input );

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ )
		prediction_step ( bench.duel, idle );

	for ( int32_t shot = 0; shot < 60; shot++ ) {

		lathe::input fire;

		fire.aim.x = static_cast < float > ( shot % 12 - 6 ) * 0.02f + 0.01f;
		fire.buttons = 1;
		fire.pressed = 1;
		prediction_step ( bench.duel, fire );

		for ( int32_t t = 0; t < 6; t++ )
			prediction_step ( bench.duel, idle );

	}

	for ( int32_t t = 0; t < PREDICTION_RATE; t++ )
		prediction_step ( bench.duel, idle );

	int32_t hits = 0;
	int32_t agreed = 0;
	int32_t present = 0;

	if ( !report.same ( bench.ruled.count ( ), 60, "every shot reaches the server" ) || !report.same ( bench.seen.count ( ), 60, "and each was cast once where it was fired" ) ) {

		acting_close ( bench );

		return;

	}

	for ( int32_t i = 0; i < 60; i++ ) {

		hits += bench.seen [ i ].bone != 0 ? 1 : 0;
		agreed += bench.seen [ i ].bone == bench.ruled [ i ].bone && stock::abs ( bench.seen [ i ].distance - bench.ruled [ i ].distance ) < 0.02f ? 1 : 0;
		present += bench.seen [ i ].bone == bench.plain [ i ].bone && stock::abs ( bench.seen [ i ].distance - bench.plain [ i ].distance ) < 0.02f ? 1 : 0;

	}

	report.expect ( hits >= 10 && hits < 60, stock::text ( stock::writer ( ).add ( "some shots at a runner's knees hit a leg and some pass: " ).number ( hits ).add ( " of 60 hit" ).get ( ) ).get ( ) );
	report.same ( agreed, 60, "the server finds the same part at the same distance as the shooter" );
	report.expect ( present < 50, stock::text ( stock::writer ( ).add ( "where the legs as they are on the server now would have answered alike for only " ).number ( present ).get ( ) ).get ( ) );
	acting_close ( bench );

}

void tests::damaged_figures_are_refused ( check& report ) {

	net::figure sent;
	net::figure back;
	stock::pack_writer out;

	sent.tick = 900;

	for ( int32_t i = 0; i < 40; i++ )
		sent.bytes.push ( static_cast < uint8_t > ( i * 7 ) );

	net::figures_write ( sent, nullptr, out );
	out.finish ( );

	stock::pack_reader whole ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( net::figures_read ( whole, nullptr, back ) && net::figures_same ( sent, back ), "a state reads back" );

	stock::pack_writer again;

	net::figures_write ( sent, &sent, again );
	again.finish ( );
	report.same ( again.bytes.count ( ), 1, "one the other side holds takes a single bit" );

	int32_t taken = 0;

	for ( int32_t cut = 0; cut < out.bytes.count ( ); cut++ ) {

		stock::pack_reader part ( out.bytes.data ( ), cut );

		taken += net::figures_read ( part, nullptr, back ) ? 1 : 0;

	}

	report.same ( taken, 0, "none cut short is taken" );

	stock::pack_writer big;

	big.flag ( true );
	big.signed_varint ( 5 );
	big.varint ( FIGURES_BYTES_MOST + 1 );
	big.finish ( );

	stock::pack_reader much ( big.bytes.data ( ), big.bytes.count ( ) );

	report.expect ( !net::figures_read ( much, nullptr, back ), "nor one that claims more bytes than a state may have" );

}

void tests::acting_tests ( suite& into ) {

	into.add ( "a_steady_walk_is_sent_once_a_second", a_steady_walk_is_sent_once_a_second );
	into.add ( "a_shot_hits_the_part_the_shooter_saw", a_shot_hits_the_part_the_shooter_saw );
	into.add ( "damaged_figures_are_refused", damaged_figures_are_refused );

}