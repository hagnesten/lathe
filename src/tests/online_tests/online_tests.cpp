#include "tests/online_tests/online_tests.h"
#include "tests/sessions_tests/sessions_tests.h"
#include "workshop/networking/networking.h"
#include "program/relaying/relaying.h"
#include "ship/meter/meter.h"
#include "play/delays/delays.h"
#include "world/cells/cells.h"
#include "world/commands/commands.h"
#include "world/events/events.h"
#include "world/queries/queries.h"
#include "world/resources/resources.h"
#include "world/binary/binary.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/codecs/hex/hex.h"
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
	online_request_type ( *host->in );

	return 0;

}

int32_t tests::online_request_type ( world::world& in ) {

	int32_t type = world::types_find ( in.types, "test::change_map" );
	world::type_record made;
	stock::text why;

	if ( type >= 0 )
		return type;

	made.name = stock::text ( "test::change_map" );
	made.role = world::type_role::EVENT;
	made.size = 4;
	made.align = 4;
	made.flow = TYPES_FLOW_TO_SERVER;
	made.needs = stock::text ( "change map" );
	made.fields.push ( world::field_make ( "sender", world::field_kind::INT32, 0 ) );
	world::types_add ( in.types, made, type, why );

	return type;

}

void tests::online_hears ( world::system_context& context ) {

	stock::list < int32_t >& from = *static_cast < stock::list < int32_t >* > ( context.record->given );
	int32_t count = 0;
	const uint8_t* requests = world::events_read ( *context.in, online_request_type ( *context.in ), count );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t sender = -1;

		stock::bytes_copy ( &sender, requests + i * 4, 4 );
		from.push ( sender );

	}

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

bool tests::online_bench::open ( check& report, code::module_entry entry ) {

	const char* actions = "lathe actions 1\naction move stick move\nbind move keys \"A\" \"D\" \"W\" \"S\"\n";
	world::world authored;
	stock::text why;

	world::world_start ( authored );
	game.alone = &alone;
	game.game.time.rate = rate;
	game.game.modules.push ( entry );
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

void tests::online_bench::ask ( lathe::online_act act, const stock::text& address, const char* password ) {

	lathe::online_request asking;

	asking.act = act;
	asking.address = address.get ( );
	asking.password = password;
	asking.port = 0;
	asking.only_here = true;
	match::online_hear ( &game, asking );

}

void tests::online_bench::host ( online_bench* const* benches, int32_t count, int64_t& now, const char* password ) {

	ask ( lathe::online_act::HOST, stock::text ( ), password );
	online_steps ( benches, count, now, 50 );

}

stock::text tests::online_bench::door ( ) const {

	return game.served ? os::address_print ( match::hosted_door ( *game.served ) ) : stock::text ( );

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
	asking.act = lathe::online_act::STEADY;
	asking.delay = 80;
	match::online_hear ( &guest.game, asking );
	online_steps ( both, 2, now, 500 );
	report.expect ( stock::abs ( guest.game.player->session.behind / PREDICTION_RATE - 0.08 ) < 0.0001, "a visitor who asks for 80 ms sees the others that far behind" );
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

void tests::a_player_who_names_a_key_joins_no_other_server ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	int64_t now = 1000000000ll;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	host.host ( both, 2, now, nullptr );

	if ( !report.expect ( host.game.served != nullptr, "a game is hosted" ) )
		return;

	stock::text key = stock::hex_write ( host.game.served->server.link.open_key, PACKETS_KEY_BYTES );
	stock::text other = stock::writer ( ).add ( key [ 0 ] == '1' ? "2" : "1" ).add ( key.part ( 1, key.size ( ) - 1 ) ).take ( );

	guest.ask ( lathe::online_act::JOIN, stock::writer ( ).add ( host.door ( ) ).add ( "#" ).add ( other ).take ( ), nullptr );
	online_steps ( both, 2, now, 200 );
	report.expect ( !guest.game.playing && guest.ended ( ) == lathe::NETWORK_END_STRANGER, "a server with another key than the one named is not joined" );
	guest.ask ( lathe::online_act::JOIN, stock::writer ( ).add ( host.door ( ) ).add ( "#12" ).take ( ), nullptr );
	online_steps ( both, 2, now, 1 );
	report.expect ( !guest.game.player && guest.ended ( ) == lathe::NETWORK_END_FAILED && guest.game.problem.find ( "64 digits" ) > 0, guest.game.problem.get ( ) );
	guest.ask ( lathe::online_act::JOIN, stock::writer ( ).add ( host.door ( ) ).add ( "#" ).add ( key ).take ( ), nullptr );
	online_steps ( both, 2, now, 200 );
	report.expect ( guest.game.playing, "the one with that key is" );

}

void tests::a_shared_game_is_joined_by_its_code ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	int64_t now = 1000000000ll;
	net::relay relay;
	net::net_wire post;
	os::socket_error failed = os::socket_error::NONE;
	stock::text why;

	if ( !host.open ( report ) || !guest.open ( report ) || !report.expect ( net::rooms_start ( relay, net::relay_settings ( ), why ) && net::wire_open_socket ( post, os::address_loopback ( os::address_family::V4, 0 ), failed ), "a relay opens on this computer" ) )
		return;

	auto play = [ & ] ( int32_t frames ) {

		for ( int32_t i = 0; i < frames; i++ ) {

			online_steps ( both, 2, now, 1 );
			program::relaying_pass ( relay, post, now );

		}

	};

	lathe::online_request asking;

	asking.act = lathe::online_act::SHARE;
	host.game.game.rules.relay = os::address_print ( post.address );
	guest.game.game.rules.relay = host.game.game.rules.relay;
	match::online_hear ( &host.game, asking );
	asking.act = lathe::online_act::LIST;
	asking.name = "Friday night";
	match::online_hear ( &host.game, asking );
	asking.act = lathe::online_act::BROWSE;
	asking.shown = true;
	match::online_hear ( &guest.game, asking );
	host.ask ( lathe::online_act::HOST, stock::text ( ), nullptr );
	play ( 100 );

	stock::text code ( match::online_code ( &host.game ) );

	if ( !report.expect ( host.game.playing && code.size ( ) == NOTES_CODE_LETTERS + 1, host.game.problem.empty ( ) ? "a hosted game that is shared has a code" : host.game.problem.get ( ) ) )
		return;

	guest.ask ( lathe::online_act::JOIN, stock::text ( "2222-2222" ), nullptr );
	play ( 100 );
	report.expect ( !guest.game.player && guest.ended ( ) == lathe::NETWORK_END_CODE, "a code nobody has leads nowhere, and the player is told so" );
	play ( 1500 );

	const lathe::listing* listed = nullptr;
	int32_t shown = match::online_listings ( &guest.game, &listed );

	if ( !report.expect ( shown == 1 && stock::text ( listed [ 0 ].name ) == stock::text ( "Friday night" ) && listed [ 0 ].players == 1 && listed [ 0 ].most == 16 && !listed [ 0 ].locked, "the player finds the game in the list, with one of its 16 places taken" ) )
		return;

	guest.ask ( lathe::online_act::JOIN, stock::text ( listed [ 0 ].code ), nullptr );
	play ( 400 );
	report.expect ( guest.game.playing && net::server_side_clients ( host.game.served->server ) == 2, guest.game.problem.empty ( ) ? "the right one leads into the game" : guest.game.problem.get ( ) );
	host.ask ( lathe::online_act::LEAVE, stock::text ( ), nullptr );
	play ( 50 );
	report.expect ( net::rooms_count ( relay ) == 0 && stock::equal ( match::online_code ( &host.game ), "" ), "and is gone when the host leaves" );
	net::wire_close ( post );

}

void tests::two_players_who_seek_a_match_get_one ( check& report ) {

	online_bench first;
	online_bench second;
	online_bench* both [ 2 ] = { &first, &second };
	int64_t now = 1000000000ll;
	net::relay relay;
	net::net_wire post;
	os::socket_error failed = os::socket_error::NONE;
	stock::text why;
	lathe::online_request asking;
	lathe::match_wish wish;

	if ( !first.open ( report ) || !second.open ( report ) || !report.expect ( net::rooms_start ( relay, net::relay_settings ( ), why ) && net::wire_open_socket ( post, os::address_loopback ( os::address_family::V4, 0 ), failed ), "a relay opens on this computer" ) )
		return;

	wish.kind = "duel";
	asking.act = lathe::online_act::SEEK;
	asking.wish = &wish;

	for ( online_bench* one : both ) {

		one->game.game.rules.relay = os::address_print ( post.address );
		match::online_hear ( &one->game, asking );

	}

	for ( int32_t i = 0; i < 1500; i++ ) {

		online_steps ( both, 2, now, 1 );
		program::relaying_pass ( relay, post, now );

	}

	report.expect ( first.game.playing && second.game.playing && ( first.game.served != nullptr ) != ( second.game.served != nullptr ), "six seconds after both asked for a duel they are in one game, and one of them hosts it" );
	report.expect ( relay.seekers.empty ( ) && net::rooms_count ( relay ) == 1 && net::rooms_guests ( relay ) == 1, "the relay leads one game, which the other player joined through it, and nobody seeks any longer" );
	net::wire_close ( post );

}

void tests::a_lost_player_comes_back_to_its_seat ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	online_bench* alone = &host;
	int64_t now = 1000000000ll;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	host.host ( both, 2, now, nullptr );
	guest.ask ( lathe::online_act::JOIN, host.door ( ), nullptr );
	online_steps ( both, 2, now, 250 );

	if ( !report.expect ( host.game.playing && guest.game.playing, "both are in" ) )
		return;

	const net::server_side& server = host.game.served->server;
	int32_t slot = guest.game.player->session.slot;

	online_steps ( &alone, 1, now, 1500 );
	report.expect ( server.seats [ slot ].state == net::seat_state::AWAY && online_avatars ( *host.game.served->play.in ) == 2, "six seconds of silence empty the guest's seat, and its body stays" );
	report.same ( net::server_side_clients ( server ), 1, "one player is counted" );

	bool joining = false;

	for ( int32_t i = 0; i < 4000 && server.seats [ slot ].state == net::seat_state::AWAY; i++ ) {

		online_steps ( both, 2, now, 1 );

		if ( guest.game.before )
			joining = world::resource_read ( *guest.game.before->play->in, guest.game.before->play->in->types.network ) [ __builtin_offsetof ( lathe::network, joining ) ] != 0;

	}

	online_steps ( both, 2, now, 250 );
	report.expect ( joining, "while the guest finds its way back it is shown the game as it last was, and told that it is joining" );

	if ( !report.expect ( guest.game.playing && !guest.game.before && !guest.alone.in, guest.game.problem.empty ( ) ? "the guest is back without asking" : guest.game.problem.get ( ) ) )
		return;

	report.expect ( guest.game.player->session.slot == slot && online_avatars ( *guest.game.player->play->in ) == 2 && net::client_side_owned ( guest.game.player->session ).valid ( ), "in the same seat, with the same body" );
	host.game.served->server.settings.held = 2000000000ll;
	online_steps ( &alone, 1, now, 2000 );
	report.expect ( server.seats [ slot ].state == net::seat_state::FREE, "a seat nobody comes back to is given up when its time is over" );

}

void tests::a_password_and_a_full_server_turn_people_away ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench late;
	online_bench* all [ 3 ] = { &host, &guest, &late };
	int64_t now = 1000000000ll;

	if ( !host.open ( report ) || !guest.open ( report ) || !late.open ( report ) )
		return;

	host.game.game.rules.players = 2.0;
	host.host ( all, 3, now, "open sesame" );

	if ( !report.expect ( host.game.playing, "the host joins its own server with the password it gave" ) )
		return;

	guest.ask ( lathe::online_act::JOIN, host.door ( ), "open says me" );
	online_steps ( all, 3, now, 200 );
	report.expect ( guest.game.player && !guest.game.player->session.welcomed, "a wrong password is not answered at once" );
	online_steps ( all, 3, now, 100 );
	report.expect ( !guest.game.player && guest.ended ( ) == lathe::NETWORK_END_PASSWORD && net::server_side_clients ( host.game.served->server ) == 1, "but a second later, with the reason" );
	guest.ask ( lathe::online_act::JOIN, host.door ( ), "open sesame" );
	online_steps ( all, 3, now, 100 );
	report.expect ( guest.game.playing, "the right one lets the guest in" );
	late.ask ( lathe::online_act::JOIN, host.door ( ), "open sesame" );
	online_steps ( all, 3, now, 100 );
	report.expect ( !late.game.player && late.ended ( ) == lathe::NETWORK_END_FULL, "a third is told that a server for two is full" );

}

void tests::watchers_see_the_game_without_playing ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	int64_t now = 1000000000ll;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	host.game.game.rules.players = 1.0;
	host.game.game.rules.watchers = 1.0;
	host.host ( both, 2, now, nullptr );
	guest.ask ( lathe::online_act::WATCH, host.door ( ), nullptr );
	online_steps ( both, 2, now, 250 );

	if ( !report.expect ( guest.game.playing, guest.game.problem.empty ( ) ? "a watcher gets in though every player's place is taken" : guest.game.problem.get ( ) ) )
		return;

	lathe::network told;
	const world::world& seen = *guest.game.player->play->in;

	stock::bytes_copy ( &told, world::resource_read ( seen, seen.types.network ), sizeof ( told ) );
	report.expect ( told.watching && told.slot == -1 && told.role == lathe::NETWORK_CLIENT, "and is told that it watches and has no slot" );
	report.expect ( online_avatars ( *guest.game.player->play->in ) == 1 && online_avatars ( *host.game.served->play.in ) == 1 && net::server_side_clients ( host.game.served->server ) == 1, "the one player is all there is to see, and the game hears of nobody else" );

}

void tests::watchers_are_kept_behind_the_players ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	int64_t now = 1000000000ll;
	const int64_t late = 3 * PREDICTION_RATE;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	host.game.game.rules.players = 1.0;
	host.game.game.rules.watchers = 1.0;
	host.game.game.rules.late = 3.0;
	host.host ( both, 2, now, nullptr );

	net::server_side& server = host.game.served->server;
	net::client_side& own = host.game.player->session;

	guest.ask ( lathe::online_act::WATCH, host.door ( ), nullptr );
	host.held.keys [ static_cast < int32_t > ( input::devices_key_named ( "W" ) ) ] = true;

	while ( server.tick < late - PREDICTION_RATE / 4 )
		online_steps ( both, 2, now, 1 );

	if ( !report.expect ( !guest.game.playing && guest.game.player && !guest.game.player->session.welcomed, "for the first three seconds a watcher is told nothing" ) )
		return;

	stock::list < double > places;
	int64_t first = server.tick;
	int32_t shown = 0;
	double start [ 3 ] = { };

	prediction_place ( *server.in, net::ids_local ( server.replicas.ids, own.owned_net ), start );
	places.push ( start [ 2 ] );

	int64_t soonest = LATHE_INT64_MOST;
	double worst = 0.0;

	for ( int32_t i = 0; i < 1500; i++ ) {

		double place [ 3 ] = { };

		online_steps ( both, 2, now, 1 );
		prediction_place ( *server.in, net::ids_local ( server.replicas.ids, own.owned_net ), place );

		while ( first + places.count ( ) <= server.tick )
			places.push ( place [ 2 ] );

		if ( !guest.game.playing )
			continue;

		const net::client_side& seen = guest.game.player->session;
		int64_t at = seen.replicas.server_tick - first;

		soonest = stock::min ( soonest, server.tick - seen.replicas.server_tick );

		const int32_t* row = seen.poses.index.find ( own.owned_net );

		if ( at < 0 || !row || seen.poses.entities [ *row ].samples.back ( ).tick != seen.replicas.server_tick )
			continue;

		worst = stock::max ( worst, stock::abs ( seen.poses.entities [ *row ].samples.back ( ).place [ 2 ] - places [ static_cast < int32_t > ( at ) ] ) );
		shown++;

	}

	report.expect ( shown > 500 && soonest >= late, stock::writer ( ).add ( "after that it sees the game, never less than " ).number ( late ).add ( " ticks behind: " ).number ( soonest ).get ( ) );
	report.expect ( worst < 0.001 && stock::abs ( places.back ( ) ) > 5.0, stock::writer ( ).add ( "as it was then, to " ).fixed ( worst * 1000.0, 3 ).add ( " mm" ).get ( ) );
	report.expect ( server.delayed.tape.stretches.count ( ) <= late / REELS_STRETCH + 2, "and the server keeps no more of the game than it still has to show" );

}

bool tests::online_three ( check& report, online_bench* const* three, int64_t& now ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !three [ i ]->open ( report ) )
			return false;

		three [ i ]->game.game.rules.hand_over = 1.0;

	}

	three [ 0 ]->host ( three, 3, now, "door" );

	for ( int32_t i = 1; i < 3; i++ ) {

		three [ i ]->ask ( lathe::online_act::JOIN, three [ 0 ]->door ( ), "door" );
		online_steps ( three, 3, now, 100 );

	}

	three [ 2 ]->held.keys [ static_cast < int32_t > ( input::devices_key_named ( "W" ) ) ] = true;
	online_steps ( three, 3, now, 600 );

	return report.expect ( three [ 1 ]->game.playing && three [ 2 ]->game.playing && three [ 1 ]->game.player->session.heir.copy.tick > 0 && three [ 2 ]->game.player->session.next.known, "two visitors play; the first is kept ready to host and the second told where" );

}

void tests::players_draw_from_the_seed_of_the_game_they_join ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	int64_t now = 1000000000ll;
	lathe::random_settings seeds [ 4 ];

	host.game.game.time.seed = TIMING_SEED_NEW;
	guest.game.game.time.seed = TIMING_SEED_NEW;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	world::cells_resource ( *guest.alone.in, guest.alone.in->types.random_settings, seeds [ 0 ] );
	host.host ( both, 2, now, nullptr );
	guest.ask ( lathe::online_act::JOIN, host.door ( ), nullptr );
	online_steps ( both, 2, now, 200 );

	if ( !report.expect ( host.game.playing && guest.game.playing, "two players are in a game whose project asks for a new seed at every start" ) )
		return;

	world::world& server = *host.game.served->play.in;
	world::world& here = *host.game.player->play->in;
	world::world& there = *guest.game.player->play->in;

	world::cells_resource ( server, server.types.random_settings, seeds [ 1 ] );
	world::cells_resource ( here, here.types.random_settings, seeds [ 2 ] );
	world::cells_resource ( there, there.types.random_settings, seeds [ 3 ] );
	report.expect ( seeds [ 0 ].seed != TIMING_SEED && seeds [ 1 ].seed != TIMING_SEED && seeds [ 0 ].seed != seeds [ 1 ].seed, "each game started with a seed of its own" );
	report.expect ( seeds [ 2 ].seed == seeds [ 1 ].seed && seeds [ 3 ].seed == seeds [ 1 ].seed, "and both players took over the server's" );

}

void tests::a_thousand_ticks_a_second_are_kept_at_sixty_frames ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	int64_t now = 1000000000ll;

	host.rate = 1000;
	guest.rate = 1000;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	host.host ( both, 2, now, nullptr );
	guest.ask ( lathe::online_act::JOIN, host.door ( ), nullptr );
	online_steps ( both, 2, now, 250 );

	if ( !report.expect ( host.game.playing && guest.game.playing, "two players are in a game of 1000 ticks a second" ) )
		return;

	const net::server_side& server = host.game.served->server;
	const net::seat& seat = server.seats [ guest.game.player->session.slot ];
	int64_t began = server.tick;
	int64_t ran = guest.game.player->session.tick;
	int64_t missing = seat.missing;

	for ( int32_t i = 0; i < 120; i++, now += 1000000000ll / 60 )
		for ( online_bench* one : both )
			match::online_update ( one->game, now, &one->held );

	report.expect ( stock::abs ( server.tick - began - 2000 ) <= 17, stock::writer ( ).add ( "a server that is asked 60 times a second for two seconds runs all of its ticks: " ).number ( server.tick - began ).get ( ) );
	report.expect ( stock::abs ( guest.game.player->session.tick - ran - 2000 ) <= 60, stock::writer ( ).add ( "and so does a player: " ).number ( guest.game.player->session.tick - ran ).get ( ) );
	report.expect ( seat.missing - missing <= 60, stock::writer ( ).add ( "and the input of every tick reaches the server, but for those until the player is a frame ahead: " ).number ( seat.missing - missing ).add ( " missing" ).get ( ) );

}

void tests::a_game_goes_on_when_its_host_leaves ( check& report ) {

	online_bench host;
	online_bench heir;
	online_bench other;
	online_bench* three [ 3 ] = { &host, &heir, &other };
	int64_t now = 1000000000ll;

	if ( !online_three ( report, three, now ) )
		return;

	int64_t tick = host.game.served->server.tick;
	int32_t slot = other.game.player->session.slot;
	uint32_t net = other.game.player->session.owned_net;
	double before [ 3 ] = { };
	double after [ 3 ] = { };

	net::server_side_seat_ask ( &host.game.served->server, { lathe::seat_act::ALLOW, slot, "kick" } );
	online_steps ( three, 3, now, 300 );
	prediction_place ( *host.game.served->play.in, net::ids_local ( host.game.served->server.replicas.ids, net ), before );
	host.ask ( lathe::online_act::LEAVE, stock::text ( ), nullptr );
	online_steps ( three, 3, now, 100 );

	if ( !report.expect ( heir.game.served && heir.game.playing && !heir.game.before && other.game.playing && !other.game.before, "within 0.4 seconds the first visitor hosts and both play on" ) )
		return;

	const net::client_side& session = other.game.player->session;

	prediction_place ( *heir.game.served->play.in, net::ids_local ( heir.game.served->server.replicas.ids, session.owned_net ), after );
	report.expect ( heir.game.served->server.tick > tick && session.slot == slot, "the ticks go on and the other has its own place" );
	report.expect ( stock::abs ( before [ 2 ] ) > 5.0 && stock::abs ( after [ 2 ] - before [ 2 ] ) < 1.5 * PREDICTION_SPEED, stock::writer ( ).add ( "its player walks on from where it was: " ).fixed ( before [ 2 ], 2 ).add ( " m, then " ).fixed ( after [ 2 ], 2 ).get ( ) );
	report.expect ( net::rights_has ( session.rights, "kick" ) && !net::rights_has ( session.rights, "ban" ) && heir.game.player->session.rights.every, "with the rights it was given, and the new host has every right" );
	report.expect ( !host.game.served && host.alone.in && net::server_side_clients ( heir.game.served->server ) == 2, "whoever left plays alone" );
	online_steps ( three, 3, now, 600 );
	report.expect ( session.heir.copy.tick > 0, "the other is now the one kept ready" );
	heir.ask ( lathe::online_act::LEAVE, stock::text ( ), nullptr );
	online_steps ( three, 3, now, 100 );
	report.expect ( other.game.served && other.game.playing && other.game.player->session.slot == slot, "and goes on alone when that host leaves too" );

}

void tests::a_game_too_busy_to_copy_every_second_is_copied_less_often ( check& report ) {

	online_bench host;
	online_bench heir;
	online_bench other;
	online_bench* three [ 3 ] = { &host, &heir, &other };
	int64_t now = 1000000000ll;

	if ( !online_three ( report, three, now ) )
		return;

	net::server_side& server = host.game.served->server;
	const net::heir_copy& kept = heir.game.player->session.heir.copy;
	stock::random_state random = stock::random_seeded ( 12 );
	stock::list < world::entity > things;
	int32_t waiting = 0;
	int32_t copies = 0;
	int64_t seen = kept.tick;

	for ( int32_t i = 0; i < 8000; i++ )
		things.push ( world::world_create_with ( *server.in, &server.in->types.position, 1 ) );

	for ( int32_t i = 0; i < 100; i++ ) {

		for ( world::entity one : things ) {

			double* place = reinterpret_cast < double* > ( world::world_write ( *server.in, one, server.in->types.position ) );

			for ( int32_t axis = 0; axis < 3; axis++ )
				place [ axis ] = stock::random_unit ( random ) * 1000.0 / 7.0;

		}

		online_steps ( three, 3, now, 50 );
		waiting = stock::max ( waiting, net::reliable_waiting ( net::endpoint_link ( server.link, server.seats [ server.heir.slot ].link )->reliable_out ) );
		copies += kept.tick > seen ? 1 : 0;
		seen = kept.tick;

	}

	report.expect ( waiting < 400, stock::writer ( ).add ( "20 seconds of 8000 things that move at random never leave more than one copy to send: " ).number ( waiting ).add ( " parts of 1 KB waited" ).get ( ) );
	report.expect ( copies >= 5 && copies < 20, stock::writer ( ).add ( "and the next host still gets a copy when there is room: " ).number ( copies ).get ( ) );

}

void tests::a_game_goes_on_when_its_host_is_lost ( check& report ) {

	online_bench host;
	online_bench heir;
	online_bench other;
	online_bench* three [ 3 ] = { &host, &heir, &other };
	int64_t now = 1000000000ll;

	if ( !online_three ( report, three, now ) )
		return;

	int32_t slot = other.game.player->session.slot;
	int64_t gone = now;

	while ( now - gone < 20000000000ll && !( heir.game.served && !heir.game.before && !other.game.before && other.game.playing ) )
		online_steps ( three + 1, 2, now, 1 );

	report.expect ( now - gone < 15000000000ll, stock::writer ( ).add ( "a host that stops answering is replaced, " ).fixed ( ( now - gone ) / 1.0e9, 1 ).add ( " s later" ).get ( ) );

	if ( heir.game.served && other.game.player )
		report.expect ( other.game.player->session.slot == slot && net::server_side_clients ( heir.game.served->server ) == 2, "and both are in the game that goes on" );

}

void tests::a_damaged_copy_for_the_next_host_is_refused ( check& report ) {

	world::world in;
	net::heir_copy first;
	net::heir_copy second;
	net::heir_copy got;
	stock::pack_writer whole;
	stock::pack_writer step;
	stock::list < uint8_t > sent;
	stock::list < uint8_t > read;
	stock::random_state random = stock::random_seeded ( 77 );

	world::world_start ( in );
	prediction_types ( in );

	for ( int32_t i = 0; i < 40; i++ )
		sessions_avatar ( in, i );

	net::heir_copy* copies [ 2 ] = { &first, &second };

	for ( net::heir_copy* one : copies ) {

		one->tick = one == &first ? 64 : 128;
		one->host = 0;
		one->seats.resize ( 3 );
		one->seats [ 1 ].taken = true;
		one->seats [ 1 ].ticketed = true;
		one->seats [ 1 ].ticket [ 5 ] = 9;
		net::rights_set ( one->seats [ 1 ].rights, "kick", true );
		world::binary_write_types ( in, one->types );
		world::binary_write_state ( in, one->state.bytes, &one->state.parts );
		sessions_avatar ( in, 50 );

	}

	net::heirs_copy_write ( net::heir_copy ( ), first, whole );
	net::heirs_copy_write ( first, second, step );

	stock::pack_reader early ( step.bytes.data ( ), step.bytes.count ( ) );

	report.expect ( !net::heirs_copy_read ( early, got ), "a change is not taken without what it changes" );

	stock::pack_reader reader ( whole.bytes.data ( ), whole.bytes.count ( ) );
	stock::pack_reader later ( step.bytes.data ( ), step.bytes.count ( ) );

	report.expect ( net::heirs_copy_read ( reader, got ) && net::heirs_copy_read ( later, got ) && got.tick == 128 && got.seats [ 1 ].ticket [ 5 ] == 9 && net::rights_has ( got.seats [ 1 ].rights, "kick" ), "a whole copy and then a change of it are read" );
	net::heirs_world ( got, read );
	net::heirs_world ( second, sent );
	report.expect ( read.count ( ) == sent.count ( ) && stock::bytes_equal ( read.data ( ), sent.data ( ), sent.count ( ) ), "and give the same world, byte for byte" );
	report.expect ( step.bytes.count ( ) < whole.bytes.count ( ) / 3, stock::writer ( ).add ( "a change takes " ).number ( step.bytes.count ( ) ).add ( " bytes and the whole " ).number ( whole.bytes.count ( ) ).get ( ) );

	int32_t taken = 0;

	for ( int32_t cut = 0; cut < whole.bytes.count ( ); cut++ ) {

		stock::pack_reader short_one ( whole.bytes.data ( ), cut );

		got = net::heir_copy ( );
		taken += net::heirs_copy_read ( short_one, got ) ? 1 : 0;

	}

	report.same ( taken, 0, "a copy cut short anywhere is refused" );

	for ( int32_t i = 0; i < 2000; i++ ) {

		stock::list < uint8_t > bad = i % 2 ? whole.bytes : step.bytes;
		world::world into;
		stock::text why;

		for ( int32_t k = 0; k < 3; k++ )
			bad [ static_cast < int32_t > ( stock::random_below ( random, bad.count ( ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );

		stock::pack_reader damaged ( bad.data ( ), bad.count ( ) );

		got = i % 2 ? net::heir_copy ( ) : first;

		if ( !net::heirs_copy_read ( damaged, got ) )
			continue;

		world::world_start ( into );
		net::heirs_world ( got, read );
		world::binary_read ( into, read.data ( ), read.count ( ), why );

	}

}

void tests::the_meter_names_what_is_wrong ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;
	match::meter seen;

	rough.delay = 20000000ll;
	rough.loss = 0.1f;
	rough.seed = 1010;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a server and a client connect" ) )
		return;

	for ( int32_t t = 0; t < PREDICTION_RATE * 10; t++ ) {

		prediction_step ( bench, lathe::input ( ) );
		match::metering_frame ( seen, bench.player, bench.now );

	}

	report.expect ( seen.known && seen.facts.frames > 63.0 && seen.facts.frames < 65.0 && seen.facts.trip > 0.04 && seen.facts.trip < 0.08, stock::writer ( ).add ( "a second of play is read as " ).fixed ( seen.facts.frames, 1 ).add ( " frames and a round trip of " ).fixed ( seen.facts.trip * 1000.0, 1 ).add ( " ms" ).get ( ) );
	report.expect ( seen.facts.lost > 0.03 && seen.facts.lost < 0.25 && match::metering_cause ( seen.facts ) == match::meter_cause::CONNECTION, stock::writer ( ).add ( "one packet in ten lost is the connection's doing: " ).fixed ( seen.facts.lost * 100.0, 1 ).add ( "%" ).get ( ) );
	bench.authority.replicas.load = 1.25f;

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ ) {

		prediction_step ( bench, lathe::input ( ) );
		match::metering_frame ( seen, bench.player, bench.now );

	}

	report.expect ( seen.facts.load == 1.25 && match::metering_cause ( seen.facts ) == match::meter_cause::SERVER, "a server whose ticks take 125% of its time says so, and is named before the connection" );

	for ( int32_t t = 0; t < PREDICTION_RATE * 3; t++ ) {

		prediction_step ( bench, lathe::input ( ) );

		if ( t % 4 == 0 )
			match::metering_frame ( seen, bench.player, bench.now );

	}

	report.expect ( seen.facts.frames > 15.0 && seen.facts.frames < 17.0 && match::metering_cause ( seen.facts ) == match::meter_cause::COMPUTER, "and a computer that draws 16 frames a second before both" );

	match::meter_facts good;

	good.frames = 60.0;
	report.expect ( match::metering_cause ( good ) == match::meter_cause::NONE, "nothing is named when all is well" );
	good.silent = 0.6;
	report.expect ( match::metering_cause ( good ) == match::meter_cause::CONNECTION, "a server unheard for 600 ms is the connection's doing" );

}

void tests::a_press_is_followed_to_the_picture_and_the_answer ( check& report ) {

	const int64_t ms = 1000000ll;
	const int64_t wanted [ DELAYS_STAGES ] = { 3 * ms, 2 * ms, 6 * ms, 13 * ms, 1 * ms, 30 * ms, 16 * ms };
	play::delay_watch presses;
	input::change_log log;
	ship::meter_row rows [ METER_ROWS ];

	log.changes [ 0 ] = { 100 * ms, input::change_kind::KEY, 17, 0, false };
	log.changes [ 1 ] = { 101 * ms, input::change_kind::MOTION, 0, 0, false, 4.0f, 0.0f };
	log.changes [ 2 ] = { 102 * ms, input::change_kind::MOUSE, 0, 0, true };
	log.changes [ 3 ] = { 104 * ms, input::change_kind::KEY, 18, 0, true };
	log.count = 4;

	play::delays_read ( presses, log, 105 * ms );
	report.expect ( presses.pressed == 102 * ms && presses.read == 105 * ms, "the first press a frame reads is followed, not a release or a movement" );
	presses.ahead = true;
	play::delays_picture ( presses, 107 * ms, 113 * ms );
	report.expect ( presses.shown && !presses.known, "a picture that answers it before its tick shows it" );
	play::delays_tick ( presses, 102 * ms, 108 * ms, 109 * ms, 40 );
	report.expect ( presses.ran == 0, "a tick that ends as the press is made does not hold it" );
	play::delays_tick ( presses, 115 * ms, 115 * ms, 116 * ms, 41 );
	play::delays_answer ( presses, 40, 30 * ms, 140 * ms );
	report.expect ( !presses.known, "a snapshot of an earlier tick does not answer it" );
	play::delays_answer ( presses, 41, 30 * ms, 162 * ms );

	bool same = presses.known;

	for ( int32_t i = 0; i < DELAYS_STAGES; i++ )
		same = same && presses.last [ i ] == wanted [ i ];

	report.expect ( same, "a press at 102 ms, read at 105, drawn from 107 to 113, run from 115 to 116 and answered at 162 over a 30 ms trip is split at those times" );
	report.expect ( play::delays_sum ( presses.last, true ) == 11 * ms && play::delays_sum ( presses.last, false ) == 60 * ms, "so it was seen after 11 ms and answered after 60" );

	match::meter_facts online;

	report.expect ( ship::meter_rows ( &online, presses, rows ) == METER_ROWS && rows [ 6 ].value == 11.0 && rows [ 10 ].value == 60.0, "the meter of an online game lists both" );
	stock::writer said;

	ship::meter_say ( nullptr, false, stock::text ( ), said );
	said.letter ( '|' );
	ship::meter_say ( nullptr, false, stock::text ( "the server is full" ), said );
	said.letter ( '|' );
	ship::meter_say ( nullptr, true, stock::text ( "the server is full" ), said );
	report.expect ( said.take ( ) == "Not online|The server is full|Looking for a match", "without a connection it says why, unless a match is being looked for" );
	report.expect ( ship::meter_rows ( nullptr, presses, rows ) == 7 && rows [ 0 ].value == 11.0, "and of a game played alone no sending and no server" );

	play::delays_read ( presses, log, 170 * ms );
	report.expect ( presses.pressed == 104 * ms, "the next press is followed from there" );
	presses.ahead = false;
	play::delays_picture ( presses, 171 * ms, 172 * ms );
	report.expect ( !presses.shown, "a picture without the press in it does not show it" );
	play::delays_tick ( presses, 175 * ms, 175 * ms, 177 * ms, -1 );
	play::delays_picture ( presses, 178 * ms, 180 * ms );
	report.expect ( presses.last [ 0 ] == 66 * ms && play::delays_sum ( presses.last, true ) == 76 * ms && play::delays_sum ( presses.last, false ) == 73 * ms, "a game played alone answers a press when its tick has run" );

	log.changes [ 0 ] = { 200 * ms, input::change_kind::KEY, 17, 0, true };
	log.count = 1;
	play::delays_read ( presses, log, 201 * ms );
	log.changes [ 0 ].time = 2300 * ms;
	play::delays_read ( presses, log, 2100 * ms );
	report.expect ( presses.pressed == 200 * ms, "a press waits for its answer" );
	play::delays_read ( presses, log, 2301 * ms );
	report.expect ( presses.pressed == 2300 * ms, "but not for more than two seconds" );

}

void tests::a_press_online_is_answered_after_the_round_trip ( check& report ) {

	world::world authored;
	workshop::network_play playing;
	workshop::network_setup setup;
	stock::list < code::module_entry > modules;
	play::delay_watch presses;
	input::device_frame held;
	stock::text why;

	world::world_start ( authored );
	setup.clients = 1;
	setup.time.rate = 64;
	setup.conditions.delay = 30000000ll;

	if ( !report.expect ( workshop::networking_begin ( playing, authored, modules, setup, why ), why.get ( ) ) )
		return;

	const int64_t step = 15625000ll;

	for ( int32_t t = 0; t < 128; t++ )
		workshop::networking_tick ( playing, nullptr );

	held.changes.changes [ 0 ] = { playing.now - step / 2, input::change_kind::KEY, 17, 0, true };
	held.changes.count = 1;
	play::delays_read ( presses, held.changes, playing.now );

	int32_t ticks = 0;

	for ( ; ticks < 64 && !presses.answered; ticks++ ) {

		int64_t at = playing.now;

		input::stamps_window ( held.changes, at - step, step );
		workshop::networking_tick ( playing, &held );
		match::joined_presses ( *playing.guests [ 0 ], presses, at, at, at );

		if ( ticks == 0 )
			play::delays_picture ( presses, at, at );

	}

	int64_t answer = play::delays_sum ( presses.last, false );

	report.expect ( presses.known && presses.last [ static_cast < int32_t > ( play::delay_stage::TICK ) ] == step / 2, "a press half a tick old waits half a tick" );
	report.expect ( answer >= 60000000ll && answer <= 60000000ll + step * 6, stock::writer ( ).add ( "and over 30 ms each way is answered after the trip and a few ticks: " ).fixed ( static_cast < double > ( answer ) / 1.0e6, 1 ).add ( " ms" ).get ( ) );
	workshop::networking_end ( playing );

}

void tests::requests_need_the_right_the_server_gave ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	stock::list < int32_t > heard;
	world::system_record hearing;
	int64_t now = 1000000000ll;
	const int32_t nobody = 7;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	host.host ( both, 2, now, nullptr );
	guest.ask ( lathe::online_act::JOIN, host.door ( ), nullptr );
	online_steps ( both, 2, now, 200 );

	if ( !report.expect ( host.game.playing && guest.game.playing, "a host and a guest play" ) )
		return;

	net::server_side& server = host.game.served->server;
	net::client_side& own = host.game.player->session;
	net::client_side& other = guest.game.player->session;
	int32_t type = online_request_type ( *own.in );

	hearing.name = stock::text ( "hear" );
	hearing.run = online_hears;
	hearing.given = &heard;
	world::schedule_add ( host.game.served->play.plan, hearing );
	report.expect ( net::client_side_seat_ask ( &own, { lathe::seat_act::ALLOWED, own.slot, "change map" } ) && !net::client_side_seat_ask ( &other, { lathe::seat_act::ALLOWED, other.slot, "change map" } ), "the player who hosts has every right and knows it, the guest has none" );
	world::events_post ( *own.in, type, &nobody, 4 );
	world::events_post ( *other.in, type, &nobody, 4 );
	online_steps ( both, 2, now, 50 );
	report.expect ( heard.count ( ) == 1 && heard [ 0 ] == own.slot && server.events.refused == 1, "both ask for a change of map and only the host's request is heard" );
	net::client_side_seat_ask ( &other, { lathe::seat_act::ALLOW, other.slot, "change map" } );
	world::events_post ( *other.in, type, &nobody, 4 );
	online_steps ( both, 2, now, 50 );
	report.expect ( heard.count ( ) == 1 && server.events.refused == 2, "a client cannot give itself a right" );
	net::server_side_seat_ask ( &server, { lathe::seat_act::ALLOW, other.slot, "change map" } );
	online_steps ( both, 2, now, 50 );
	report.expect ( net::client_side_seat_ask ( &other, { lathe::seat_act::ALLOWED, other.slot, "change map" } ) && !net::client_side_seat_ask ( &other, { lathe::seat_act::ALLOWED, other.slot, "kick" } ), "the server gives the guest that right and no other, and the guest is told" );
	world::events_post ( *other.in, type, &nobody, 4 );
	online_steps ( both, 2, now, 50 );
	report.expect ( heard.count ( ) == 2 && heard.back ( ) == other.slot, "so its request is heard, under its own slot" );
	net::server_side_seat_ask ( &server, { lathe::seat_act::FORBID, other.slot, "change map" } );
	world::events_post ( *other.in, type, &nobody, 4 );
	online_steps ( both, 2, now, 50 );
	report.expect ( heard.count ( ) == 2 && server.events.refused == 3, "until the right is taken back" );
	net::server_side_seat_ask ( &server, { lathe::seat_act::REMOVE, other.slot, "" } );
	online_steps ( both, 2, now, 50 );
	report.expect ( !guest.game.player && guest.ended ( ) == lathe::NETWORK_END_REMOVED && net::server_side_clients ( server ) == 1 && host.game.playing, "a player the server removes is told so, and the game goes on" );

}

void tests::the_host_password_opens_every_right ( check& report ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	int64_t now = 1000000000ll;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	host.game.game.host_password = stock::text ( "keys" );
	host.host ( both, 2, now, "door" );
	guest.ask ( lathe::online_act::JOIN, host.door ( ), "door" );
	online_steps ( both, 2, now, 200 );
	report.expect ( guest.game.playing && !guest.game.player->session.rights.every, "the game's password lets a player in without rights" );
	guest.ask ( lathe::online_act::JOIN, host.door ( ), "keys" );
	online_steps ( both, 2, now, 200 );
	report.expect ( guest.game.playing && guest.game.player->session.rights.every, "the host password lets one in with all of them" );

	net::rights_held held;
	net::rights_held read;
	stock::pack_writer out;

	report.expect ( net::rights_set ( held, "kick", true ) && !net::rights_set ( held, "kick", true ) && net::rights_set ( held, "change map", true ), "a right is given once" );
	net::rights_write ( held, out );

	stock::pack_reader whole ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( net::rights_read ( whole, read ) && read.names.count ( ) == 2 && net::rights_has ( read, "change map" ) && !read.every, "rights travel by name" );

	for ( int32_t size = 0; size < out.bytes.count ( ); size++ ) {

		stock::pack_reader cut ( out.bytes.data ( ), size );
		net::rights_held broken;

		report.expect ( !net::rights_read ( cut, broken ) && broken.names.empty ( ), "a message cut short gives nothing" );

	}

}

void tests::seating_answers_no_damaged_message ( check& report ) {

	const uint8_t wanted [ SHA256_SIZE ] = {
		0x15, 0xDC, 0x22, 0xB7, 0x2F, 0x88, 0x10, 0xF6, 0xE2, 0x25, 0x85, 0x14, 0x29, 0x31, 0x8D, 0xB8,
		0xBE, 0xA8, 0xB7, 0x8B, 0x66, 0x37, 0x87, 0x1D, 0x26, 0xBA, 0x09, 0x5C, 0xEF, 0x22, 0x66, 0x4D
	};
	net::handshake_script said;
	net::join_message given;
	stock::pack_writer out;

	for ( int32_t i = 0; i < PACKETS_KEY_BYTES; i++ ) {

		said.client [ i ] = 1;
		said.server [ i ] = 2;
		said.fresh [ i ] = 3;

	}

	net::seating_proof ( stock::text ( "open sesame" ), said, given.proof );
	report.expect ( stock::bytes_equal ( given.proof, wanted, SHA256_SIZE ), "the proof is HMAC-SHA256 with the password over the label and the connection's three keys" );
	given.returning = true;
	net::seating_write ( given, out );

	int32_t taken = 0;

	for ( int32_t size = 0; size < out.bytes.count ( ); size++ ) {

		stock::pack_reader reader ( out.bytes.data ( ), size );
		net::join_message read;

		taken += net::seating_read ( reader, read ) ? 1 : 0;

	}

	report.same ( taken, 0, "a message cut short anywhere is refused" );

	stock::pack_reader reader ( out.bytes.data ( ), out.bytes.count ( ) );
	net::join_message read;

	report.expect ( net::seating_read ( reader, read ) && read.returning && !read.watching && stock::bytes_equal ( read.proof, wanted, SHA256_SIZE ), "and a whole one reads back" );

	sessions_world served;
	net::server_side server;
	net::server_settings serving;
	net::wire_hub hub;
	net::endpoint rude;
	stock::text why;

	sessions_prepare ( served, true );
	serving.players = 1;

	if ( !report.expect ( net::server_side_open ( server, served.in, served.plan, serving, nullptr, &hub, why ), why.get ( ) ) )
		return;

	int64_t now = 1000000000ll;
	int32_t ended = 0;

	for ( int32_t round = 0; round < 32; round++ ) {

		uint8_t bytes [ 3 ] = { static_cast < uint8_t > ( round ), 0xFF, 0xFF };

		net::endpoint_open_hub ( rude, net::link_settings ( ), hub, why );
		net::endpoint_connect ( rude, net::endpoint_address ( server.link ), now, why );

		for ( int32_t t = 0; t < 40 && rude.links [ 0 ].state != net::link_state::ENDED; t++, now += 10000000ll ) {

			net::endpoint_send ( rude, 0, net::channel::RELIABLE, bytes, 3 );
			net::endpoint_update ( rude, now );
			net::server_side_tick ( server, now );

		}

		ended += rude.links [ 0 ].ended == net::link_end::DISCONNECTED ? 1 : 0;

	}

	report.same ( ended, 32, "a connection whose first message is anything but a whole request to join is closed" );
	report.same ( net::server_side_clients ( server ), 0, "without a seat" );
	net::endpoint_open_hub ( rude, net::link_settings ( ), hub, why );
	net::endpoint_connect ( rude, net::endpoint_address ( server.link ), now, why );

	for ( int32_t t = 0; t < 600 && rude.links [ 0 ].state != net::link_state::ENDED; t++, now += 10000000ll ) {

		net::endpoint_update ( rude, now );
		net::server_side_tick ( server, now );

	}

	report.expect ( rude.links [ 0 ].ended == net::link_end::DISCONNECTED, "and one that says nothing is closed after five seconds" );

}

void tests::online_tests ( suite& into ) {

	into.add ( "a_player_hosts_another_joins_and_both_come_back", a_player_hosts_another_joins_and_both_come_back );
	into.add ( "joining_what_is_not_there_says_why", joining_what_is_not_there_says_why );
	into.add ( "a_player_who_names_a_key_joins_no_other_server", a_player_who_names_a_key_joins_no_other_server );
	into.add ( "a_shared_game_is_joined_by_its_code", a_shared_game_is_joined_by_its_code );
	into.add ( "two_players_who_seek_a_match_get_one", two_players_who_seek_a_match_get_one );
	into.add ( "a_lost_player_comes_back_to_its_seat", a_lost_player_comes_back_to_its_seat );
	into.add ( "a_password_and_a_full_server_turn_people_away", a_password_and_a_full_server_turn_people_away );
	into.add ( "watchers_see_the_game_without_playing", watchers_see_the_game_without_playing );
	into.add ( "watchers_are_kept_behind_the_players", watchers_are_kept_behind_the_players );
	into.add ( "players_draw_from_the_seed_of_the_game_they_join", players_draw_from_the_seed_of_the_game_they_join );
	into.add ( "a_thousand_ticks_a_second_are_kept_at_sixty_frames", a_thousand_ticks_a_second_are_kept_at_sixty_frames );
	into.add ( "a_game_goes_on_when_its_host_leaves", a_game_goes_on_when_its_host_leaves );
	into.add ( "a_game_too_busy_to_copy_every_second_is_copied_less_often", a_game_too_busy_to_copy_every_second_is_copied_less_often );
	into.add ( "a_game_goes_on_when_its_host_is_lost", a_game_goes_on_when_its_host_is_lost );
	into.add ( "a_damaged_copy_for_the_next_host_is_refused", a_damaged_copy_for_the_next_host_is_refused );
	into.add ( "the_meter_names_what_is_wrong", the_meter_names_what_is_wrong );
	into.add ( "a_press_is_followed_to_the_picture_and_the_answer", a_press_is_followed_to_the_picture_and_the_answer );
	into.add ( "a_press_online_is_answered_after_the_round_trip", a_press_online_is_answered_after_the_round_trip );
	into.add ( "requests_need_the_right_the_server_gave", requests_need_the_right_the_server_gave );
	into.add ( "the_host_password_opens_every_right", the_host_password_opens_every_right );
	into.add ( "seating_answers_no_damaged_message", seating_answers_no_damaged_message );

}