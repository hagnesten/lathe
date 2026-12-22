#include "tests/online_tests/online_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "tests/sessions_tests/sessions_tests.h"
#include "world/commands/commands.h"
#include "world/events/events.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/binary/binary.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

int32_t tests::online_entry ( lathe::registry* into ) {

	code::module_host* host = code::module_host_of ( into );
	world::system_record move;
	world::system_record seats;

	prediction_types ( *host->in );
	move.name = stock::text ( "test_move" );
	move.run = prediction_move;
	seats.name = stock::text ( "test_seats" );
	seats.run = online_seats;
	world::schedule_add ( *host->plan, move );
	world::schedule_add ( *host->plan, seats );

	return 0;

}

void tests::online_seats ( world::system_context& context ) {

	int32_t count = 0;
	const uint8_t* peers = world::events_read ( *context.in, context.in->types.net_peer, count );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t slot = -1;

		stock::bytes_copy ( &slot, peers + i * TYPES_NET_PEER_SIZE, 4 );

		if ( peers [ i * TYPES_NET_PEER_SIZE + 4 ] )
			sessions_avatar ( *context.in, slot );

	}

}

bool tests::online_bench::open ( check& report ) {

	const char* actions = "lathe actions 1\naction move stick move\nbind move keys \"A\" \"D\" \"W\" \"S\"\n";
	world::world authored;
	stock::text why;

	world::world_start ( authored );
	game.alone = &alone;
	game.game.time.rate = PREDICTION_RATE;
	game.game.modules.push ( online_entry );
	world::binary_write ( authored, game.game.world );
	alone.remembering = false;
	alone.time = game.game.time;
	match::online_listen ( game, alone );

	if ( !report.expect ( play::play_controls ( alone, actions, stock::length ( actions ), why ), why.get ( ) ) )
		return false;

	return report.expect ( play::play_open ( alone, game.game.world.data ( ), game.game.world.count ( ), game.game.modules, true ), alone.problem.get ( ) );

}

const uint8_t* tests::online_bench::network ( ) {

	return alone.in ? world::resource_read ( *alone.in, alone.in->types.network ) : nullptr;

}

uint32_t tests::online_bench::ended ( ) {

	uint32_t why = lathe::NETWORK_END_NONE;

	if ( const uint8_t* cell = network ( ) )
		stock::bytes_copy ( &why, cell + __builtin_offsetof ( lathe::network, ended ), 4 );

	return why;

}

void tests::online_steps ( online_bench* const* benches, int32_t count, int64_t& now, int32_t frames ) {

	for ( int32_t i = 0; i < frames; i++, now += ONLINE_TEST_FRAME )
		for ( int32_t b = 0; b < count; b++ )
			match::online_update ( benches [ b ]->game, now, &benches [ b ]->held );

}

int32_t tests::online_avatars ( world::world& in ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	int32_t count = 0;

	world::query_add ( all, in.types.net_input, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		count += chunk.count;

	return count;

}

void tests::a_player_hosts_another_joins_and_both_come_back ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	int64_t now = 1000000000ll;
	lathe::online_request asking;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	asking.act = lathe::online_act::HOST;
	asking.port = 0;
	asking.only_here = true;
	match::online_hear ( &host.game, asking );
	online_steps ( both, 2, now, 1 );

	if ( !report.expect ( host.game.served && host.game.player, host.game.problem.empty ( ) ? "asking to host opens a server and joins it" : host.game.problem.get ( ) ) )
		return;

	const uint8_t* told = host.network ( );

	report.expect ( !host.game.playing && told && told [ __builtin_offsetof ( lathe::network, joining ) ] == 1, "the game being played goes on until the first snapshot is in, and is told that it is joining" );

	stock::text door = os::address_print ( match::hosted_door ( *host.game.served ) );

	asking.act = lathe::online_act::JOIN;
	asking.address = door.get ( );
	match::online_hear ( &guest.game, asking );
	host.held.keys [ static_cast < int32_t > ( input::devices_key_named ( "W" ) ) ] = true;
	online_steps ( both, 2, now, 500 );

	if ( !report.expect ( host.game.playing && guest.game.playing, guest.game.problem.empty ( ) ? "both are in the online game" : guest.game.problem.get ( ) ) )
		return;

	report.expect ( !host.alone.in && !guest.alone.in && &match::online_shown ( guest.game ) == guest.game.player->play, "which takes the place of the games they played alone" );
	report.same ( online_avatars ( *guest.game.player->play->in ), 2, "the visitor sees two players" );

	uint32_t walker = net::ids_net ( host.game.player->session.replicas.ids, net::client_side_owned ( host.game.player->session ) );
	double place [ 3 ] = { };

	prediction_place ( *guest.game.player->play->in, net::ids_local ( guest.game.player->session.replicas.ids, walker ), place );
	report.expect ( stock::abs ( place [ 2 ] ) > 5.0, stock::writer ( ).add ( "and the host's player walking: " ).fixed ( place [ 2 ], 2 ).add ( " m" ).get ( ) );
	asking.act = lathe::online_act::LEAVE;
	match::online_hear ( &host.game, asking );
	online_steps ( both, 2, now, 25 );
	report.expect ( !host.game.served && !host.game.playing && host.alone.in && host.ended ( ) == lathe::NETWORK_END_LEFT, "leaving closes the server and starts the game alone again" );
	report.expect ( !guest.game.player && guest.alone.in && guest.ended ( ) == lathe::NETWORK_END_CLOSED, "and the visitor comes back to its own, told that the server closed" );

}

void tests::joining_what_is_not_there_says_why ( check& report ) {

	online_bench guest;
	online_bench* one = &guest;
	int64_t now = 1000000000ll;
	lathe::online_request asking;

	if ( !guest.open ( report ) )
		return;

	asking.act = lathe::online_act::JOIN;
	asking.address = "the server";
	match::online_hear ( &guest.game, asking );
	online_steps ( &one, 1, now, 1 );
	report.expect ( !guest.game.player && guest.ended ( ) == lathe::NETWORK_END_FAILED, guest.game.problem.get ( ) );
	asking.act = lathe::online_act::HOST;
	asking.port = 65536;
	match::online_hear ( &guest.game, asking );
	online_steps ( &one, 1, now, 1 );
	report.expect ( !guest.game.served && guest.ended ( ) == lathe::NETWORK_END_FAILED, guest.game.problem.get ( ) );

	os::udp_socket quiet;

	if ( !report.expect ( os::udp_open ( quiet, os::address_loopback ( os::address_family::V4, 0 ) ) == os::socket_error::NONE, "a socket that never answers opens" ) )
		return;

	os::net_address at;

	os::udp_local ( quiet, at );

	stock::text door = os::address_print ( at );

	asking.act = lathe::online_act::JOIN;
	asking.address = door.get ( );
	match::online_hear ( &guest.game, asking );
	online_steps ( &one, 1, now, 1 );
	report.expect ( guest.game.player && guest.ended ( ) == lathe::NETWORK_END_NONE, "joining it begins" );
	online_steps ( &one, 1, now, 5000 );
	report.expect ( !guest.game.player && guest.alone.playing && guest.ended ( ) == lathe::NETWORK_END_LOST, "and is given up within 20 seconds while the game goes on" );
	os::udp_close ( quiet );

}

void tests::online_tests ( suite& into ) {

	into.add ( "a_player_hosts_another_joins_and_both_come_back", a_player_hosts_another_joins_and_both_come_back );
	into.add ( "joining_what_is_not_there_says_why", joining_what_is_not_there_says_why );

}