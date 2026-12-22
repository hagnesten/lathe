#include "tests/budget_tests/budget_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "tests/sessions_tests/sessions_tests.h"
#include "world/resources/resources.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

double tests::budget_share ( const stock::list < int64_t >& times, double share ) {

	return static_cast < double > ( times [ static_cast < int32_t > ( ( times.count ( ) - 1 ) * share ) ] ) / 1.0e6;

}

void tests::budget_match ( check& report, int32_t rate, double byte_budget ) {

	net::wire_hub* hub = stock::create < net::wire_hub > ( stock::memory_tag::TESTS );
	sessions_world* served = stock::create < sessions_world > ( stock::memory_tag::TESTS );
	net::server_side* server = stock::create < net::server_side > ( stock::memory_tag::TESTS );
	stock::list < sessions_world* > worlds;
	stock::list < net::client_side* > clients;
	net::server_settings serving;
	stock::text why;

	sessions_prepare ( *served, true );

	double step = 1.0 / rate;

	stock::bytes_copy ( world::resource_add ( served->in, served->in.types.tick ), &step, 8 );

	world::system_record targets;

	targets.name = stock::text ( "test_targets" );
	targets.run = prediction_targets;
	targets.module = -1;
	world::schedule_add ( served->plan, targets );

	int32_t target = world::types_find ( served->in.types, "test::target" );

	for ( int32_t i = 0; i < BUDGET_ENTITIES; i++ ) {

		const int32_t types [ 4 ] = { served->in.types.position, served->in.types.rotation, served->in.types.net_entity, target };
		world::entity made = world::world_create_with ( served->in, types, i < BUDGET_MOVING ? 4 : 3 );
		const double place [ 3 ] = { ( i % 32 ) * 6.0 - 96.0, 0.0, ( i / 32 ) * 6.0 - 96.0 };
		const float facts [ 2 ] = { 1.5f + ( i % 7 ) * 0.25f, 120.0f };

		stock::bytes_copy ( world::world_write ( served->in, made, served->in.types.position ), place, 24 );

		if ( i < BUDGET_MOVING )
			stock::bytes_copy ( world::world_write ( served->in, made, target ), facts, 8 );

	}

	serving.players = BUDGET_CLIENTS;
	serving.link.seed = 77;
	serving.relevance = 50.0f;

	if ( !report.expect ( net::server_side_open ( *server, served->in, served->plan, serving, nullptr, hub, why ), why.get ( ) ) )
		return;

	int64_t now = 1000000000ll;
	int64_t tick_ns = 1000000000ll / rate;

	for ( int32_t i = 0; i < BUDGET_CLIENTS; i++ ) {

		sessions_world* place = stock::create < sessions_world > ( stock::memory_tag::TESTS );
		net::client_side* one = stock::create < net::client_side > ( stock::memory_tag::TESTS );
		net::client_settings joining;

		sessions_prepare ( *place, false );
		joining.link.seed = 1000 + i;
		net::client_side_open ( *one, place->in, place->plan, joining, net::endpoint_address ( server->link ), hub, now, why );
		worlds.push ( place );
		clients.push ( one );

	}

	stock::list < bool > made;
	stock::list < int64_t > times;
	int64_t warm = static_cast < int64_t > ( BUDGET_WARM_SECONDS ) * rate;
	int64_t total = warm + static_cast < int64_t > ( BUDGET_MEASURED_SECONDS ) * rate;
	int64_t sent_before = 0;

	made.fill ( BUDGET_CLIENTS, false );

	for ( int64_t t = 0; t < total; t++ ) {

		for ( int32_t slot = 0; slot < BUDGET_CLIENTS; slot++ ) {

			if ( !made [ slot ] && server->seats [ slot ].state == net::seat_state::TAKEN ) {

				world::entity avatar = sessions_avatar ( served->in, slot );
				const double place [ 3 ] = { ( slot % 8 ) * 4.0 - 16.0, 0.0, ( slot / 8 ) * 4.0 - 16.0 };

				stock::bytes_copy ( world::world_write ( served->in, avatar, served->in.types.position ), place, 24 );
				made [ slot ] = true;

			}

		}

		if ( t == warm ) {

			sent_before = 0;

			for ( const net::link& one : server->link.links )
				sent_before += one.counters.sent_bytes + one.counters.sent_packets * PACKETS_WIRE_OVERHEAD;

		}

		int64_t started = os::clock_now ( );

		net::server_side_tick ( *server, now );

		if ( t >= warm )
			times.push ( os::clock_now ( ) - started );

		for ( int32_t i = 0; i < BUDGET_CLIENTS; i++ ) {

			lathe::input given;

			given.move = { ( ( t / BUDGET_STEER_TICKS + i ) % 2 == 0 ? 0.5f : -0.5f ), 0.5f };
			net::client_side_update ( *clients [ i ], now, &given );

		}

		now += tick_ns;

	}

	int64_t sent_after = 0;

	for ( const net::link& one : server->link.links )
		sent_after += one.counters.sent_bytes + one.counters.sent_packets * PACKETS_WIRE_OVERHEAD;

	stock::sort_stable ( times, [ ] ( int64_t a, int64_t b ) {

		return a < b;

	} );

	double middle = budget_share ( times, 0.5 );
	double slowest = budget_share ( times, 0.99 );
	double per_client = static_cast < double > ( sent_after - sent_before ) / BUDGET_MEASURED_SECONDS / BUDGET_CLIENTS;
	int32_t joined = net::server_side_clients ( *server );
	int32_t seeing = 0;

	for ( net::client_side* one : clients )
		seeing += one->replicas.spawns > 50 ? 1 : 0;

#if defined ( LATHE_CHECKS )
	double tick_budget = 10.0;
#else
	double tick_budget = 4.0;
#endif

	stock::writer line;
	stock::writer note;

	line.add ( "64 clients and 1000 replicated entities at " ).number ( rate ).add ( " ticks a second: the median server tick takes under " ).fixed ( tick_budget, 1 ).add ( " ms and each client gets under " ).fixed ( byte_budget / 1000.0, 1 ).add ( " KB a second; measured " ).fixed ( middle, 3 ).add ( " ms median, 99% under " ).fixed ( slowest, 3 ).add ( " ms, " ).fixed ( per_client / 1000.0, 2 ).add ( " KB a second a client" );
	note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
	os::console_write ( note.get ( ), note.size ( ) );
	report.same ( joined, BUDGET_CLIENTS, "all 64 clients joined" );
	report.same ( seeing, BUDGET_CLIENTS, "and each holds the entities near it" );
	report.expect ( middle < tick_budget && per_client < byte_budget, line.get ( ) );

	for ( int32_t i = 0; i < BUDGET_CLIENTS; i++ ) {

		net::client_side_close ( *clients [ i ], now );
		stock::destroy ( clients [ i ] );
		stock::destroy ( worlds [ i ] );

	}

	net::server_side_close ( *server, now );
	stock::destroy ( server );
	stock::destroy ( served );
	stock::destroy ( hub );

}

void tests::server_keeps_its_budget_with_64_clients_and_1000_entities ( check& report ) {

	budget_match ( report, 64, 55000.0 );

}

void tests::server_keeps_its_budget_at_128_ticks_a_second ( check& report ) {

	budget_match ( report, 128, 110000.0 );

}

void tests::budget_tests ( suite& into ) {

	into.add ( "server_keeps_its_budget_with_64_clients_and_1000_entities", server_keeps_its_budget_with_64_clients_and_1000_entities );
	into.add ( "server_keeps_its_budget_at_128_ticks_a_second", server_keeps_its_budget_at_128_ticks_a_second );

}