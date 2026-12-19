#include "tests/sessions_tests/sessions_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "program/dedicated/dedicated.h"
#include "workshop/networking/networking.h"
#include "world/resources/resources.h"
#include "os/time/clock/clock.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::sessions_prepare ( sessions_world& made, bool server ) {

	world::world_start ( made.in );
	prediction_types ( made.in );

	if ( server ) {

		double step = 1.0 / PREDICTION_RATE;

		stock::bytes_copy ( world::resource_add ( made.in, made.in.types.tick ), &step, 8 );

	}

	world::system_record move;

	move.name = stock::text ( "test_move" );
	move.run = prediction_move;
	move.module = -1;
	world::schedule_add ( made.plan, move );

}

world::entity tests::sessions_avatar ( world::world& in, int32_t slot ) {

	const int32_t types [ 5 ] = { in.types.position, in.types.rotation, in.types.net_entity, in.types.net_input, world::types_find ( in.types, "test::runner" ) };
	world::entity made = world::world_create_with ( in, types, 5 );

	stock::bytes_copy ( world::world_write ( in, made, in.types.net_entity ) + 4, &slot, 4 );

	return made;

}

void tests::listen_server_plays_a_local_and_a_remote_client ( check& report ) {

	sessions_world served;
	sessions_world local;
	sessions_world remote;
	net::listen_session listening;
	net::client_side visitor;
	net::server_settings serving;
	net::client_settings joining;
	stock::text why;

	sessions_prepare ( served, true );
	sessions_prepare ( local, false );
	sessions_prepare ( remote, false );

	if ( !report.expect ( net::listen_open ( listening, served.in, served.plan, local.in, local.plan, serving, joining, os::address_loopback ( os::address_family::V4, 0 ), os::clock_now ( ), why ), why.empty ( ) ? "a listen server opens on loopback with its own player" : why.get ( ) ) )
		return;

	if ( !report.expect ( net::client_side_open ( visitor, remote.in, remote.plan, joining, net::endpoint_address ( listening.server.link ), nullptr, os::clock_now ( ), why ), "a second player joins it over UDP" ) )
		return;

	bool made [ 2 ] = { false, false };
	int64_t deadline = os::clock_now ( ) + 4000000000ll;
	float forward [ 6 ] = { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	double walked = 0.0;

	while ( os::clock_now ( ) < deadline ) {

		int64_t now = os::clock_now ( );

		net::listen_update ( listening, now, reinterpret_cast < const uint8_t* > ( forward ) );
		net::client_side_update ( visitor, now, nullptr );

		for ( int32_t slot = 0; slot < 2; slot++ ) {

			if ( !made [ slot ] && slot < listening.server.seats.count ( ) && listening.server.seats [ slot ].active ) {

				sessions_avatar ( served.in, slot );
				made [ slot ] = true;

			}

		}

		world::entity mine = net::client_side_owned ( listening.local );
		uint32_t mine_net = mine.valid ( ) ? net::ids_net ( listening.local.replicas.ids, mine ) : 0;
		world::entity seen = mine_net ? net::ids_local ( visitor.replicas.ids, mine_net ) : world::entity ( );
		const uint8_t* place = seen.valid ( ) ? world::world_read ( remote.in, seen, remote.in.types.position ) : nullptr;

		if ( place ) {

			double where [ 3 ] = { };

			stock::bytes_copy ( where, place, 24 );
			walked = where [ 2 ];

		}

		if ( walked > 2.0 && net::client_side_owned ( visitor ).valid ( ) )
			break;

		os::udp_socket* sockets [ 2 ] = { &listening.server.link.wire.socket, &visitor.link.wire.socket };
		bool ready [ 2 ] = { };

		os::udp_wait ( sockets, 2, 2000000ll, ready );

	}

	report.expect ( listening.local.welcomed && visitor.welcomed && net::server_side_clients ( listening.server ) == 2, "the server's own player and the visitor are both in" );
	report.expect ( walked > 2.0, stock::text ( stock::writer ( ).add ( "the visitor sees the host's player walk forward: " ).fixed ( walked, 2 ).add ( " m" ).get ( ) ).get ( ) );
	report.expect ( net::client_side_owned ( visitor ).valid ( ), "and has its own player to steer" );
	report.expect ( os::address_is_loopback ( net::endpoint_address ( listening.server.link ) ), "all of it on loopback" );
	net::client_side_close ( visitor, os::clock_now ( ) );
	net::listen_close ( listening, os::clock_now ( ) );

}

void tests::serve_reads_its_address_options ( check& report ) {

	stock::list < stock::text > given;
	os::net_address at;
	stock::text why;

	given.push ( stock::text ( "lathe" ) );
	given.push ( stock::text ( "serve" ) );
	report.expect ( program::dedicated_address ( given, at, why ) && os::address_print ( at ) == "127.0.0.1:27015", "a server listens on loopback port 27015 unless told otherwise" );
	given.push ( stock::text ( "--port" ) );
	given.push ( stock::text ( "28000" ) );
	report.expect ( program::dedicated_address ( given, at, why ) && at.port == 28000 && os::address_is_loopback ( at ), "--port picks the port" );
	given.push ( stock::text ( "--public" ) );
	report.expect ( program::dedicated_address ( given, at, why ) && os::address_is_every ( at ) && at.port == 28000, "--public listens on every interface" );
	given [ 3 ] = stock::text ( "70000" );
	report.expect ( !program::dedicated_address ( given, at, why ) && why.find ( "65535" ) >= 0, "a port out of range is refused with the range" );

}

void tests::editor_plays_a_server_and_clients_in_process ( check& report ) {

	world::world authored;
	workshop::network_play playing;
	stock::list < code::module_entry > modules;
	net::sim_settings conditions;
	stock::text why;

	world::world_start ( authored );

	double step = 1.0 / PREDICTION_RATE;

	stock::bytes_copy ( world::resource_add ( authored, authored.types.tick ), &step, 8 );

	const int32_t types [ 3 ] = { authored.types.position, authored.types.rotation, authored.types.net_entity };

	for ( int32_t i = 0; i < 3; i++ )
		world::world_create_with ( authored, types, 3 );

	conditions.delay = 50000000ll;
	conditions.jitter = 5000000ll;
	conditions.loss = 0.02f;
	conditions.seed = 9;

	if ( !report.expect ( workshop::networking_begin ( playing, authored, modules, 2, conditions, why ), why.empty ( ) ? "the editor starts a server and two clients" : why.get ( ) ) )
		return;

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ )
		workshop::networking_tick ( playing, nullptr );

	stock::text said = workshop::networking_report ( playing );
	int32_t mirrored = 0;

	for ( workshop::network_guest* guest : playing.guests )
		mirrored += guest->session.welcomed && guest->session.replicas.spawns == 3 ? 1 : 0;

	report.same ( net::server_side_clients ( *playing.server ), 2, "both clients join over the in-process network" );
	report.same ( mirrored, 2, "and each holds the three replicated entities of the scene, from the server and not from its own copy" );
	report.expect ( said.find ( "client 2 rtt" ) >= 0 && said.find ( "corrections" ) >= 0, stock::text ( stock::writer ( ).add ( "the status tells each connection's round trip, loss, rates, snapshot and corrections: " ).add ( said ).get ( ) ).get ( ) );

	workshop::networking_end ( playing );
	report.expect ( !playing.running && playing.guests.empty ( ) && !playing.server, "and stopping throws it all away" );

}

void tests::sessions_tests ( suite& into ) {

	into.add ( "listen_server_plays_a_local_and_a_remote_client", listen_server_plays_a_local_and_a_remote_client );
	into.add ( "serve_reads_its_address_options", serve_reads_its_address_options );
	into.add ( "editor_plays_a_server_and_clients_in_process", editor_plays_a_server_and_clients_in_process );

}