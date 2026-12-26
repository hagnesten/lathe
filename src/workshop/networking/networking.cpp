#include "workshop/networking/networking.h"
#include "workshop/playing/playing.h"
#include "workshop/project/project.h"
#include "play/recording/recording.h"
#include "stock/math/scalar/scalar.h"
#include "world/assets/assets.h"
#include "world/binary/binary.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

workshop::network_play::~network_play ( ) {

	networking_end ( *this );

}

void workshop::networking_register ( action_registry& registry ) {

	const stock::text pages = actions_choices ( static_cast < int32_t > ( sizeof ( networking_pages ) / sizeof ( networking_pages [ 0 ] ) ), [ ] ( int32_t page ) { return networking_pages [ page ]; } );
	const action_row rows [ ] = {
		{
			.name = "play_network",
			.title = "Play over the network",
			.description = "Starts the scene as a server with players that join it inside the editor, each with a game and a picture of their own, over an in-process network with the delay, jitter and loss given.",
			.menu = "Play/Network/Play over the network",
			.keywords = "multiplayer server client online lag simulate",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = networking_open,
			.arguments = {
				{ .name = "clients", .kind = argument_kind::WHOLE, .tip = "How many players join the server", .fallback = "2", .least = 1.0, .most = PROJECT_PLAYERS_MOST },
				{ .name = "delay", .kind = argument_kind::WHOLE, .tip = "Milliseconds added to every packet, each way", .fallback = "0", .least = 0.0, .most = 5000.0 },
				{ .name = "jitter", .kind = argument_kind::WHOLE, .tip = "Up to this many milliseconds more or less on each packet", .fallback = "0", .least = 0.0, .most = 1000.0 },
				{ .name = "loss", .kind = argument_kind::NUMBER, .tip = "The share of packets lost, 0 to 1", .fallback = "0", .least = 0.0, .most = 1.0 },
				{ .name = "seed", .kind = argument_kind::WHOLE, .tip = "The simulated network's random seed", .fallback = "1" }
			}
		},
		{
			.name = "network_page",
			.title = "Show a page of the Network view",
			.description = "Brings the Network view forward with its shots, its guesses, its guessed events, who is hidden from whom, or its connections.",
			.menu = "Play/Network/Show a page of the Network view",
			.keywords = "network view tab shots guesses events hidden connections",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = networking_show,
			.arguments = {
				{ .name = "page", .kind = argument_kind::CHOICE, .tip = "The page", .required = true, .choices = pages.get ( ) }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::networking_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network || !at.layout ) {

		out.message = stock::text ( "the Network view is part of the editor" );

		return false;

	}

	int32_t page = 0;

	while ( !stock::equal ( given.get ( "page" ), networking_pages [ page ] ) )
		page++;

	at.network->page = static_cast < network_page > ( page );
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::NETWORK ) );
	out.message = stock::text ( "shown in the Network view" );

	return true;

}

bool workshop::networking_open ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network ) {

		out.message = stock::text ( "networked play needs the editor or lathe --mcp" );

		return false;

	}

	network_setup setup;

	setup.clients = static_cast < int32_t > ( playing_whole ( given.get ( "clients" ) ) );
	setup.conditions.delay = playing_whole ( given.get ( "delay" ) ) * 1000000ll;
	setup.conditions.jitter = playing_whole ( given.get ( "jitter" ) ) * 1000000ll;
	setup.conditions.loss = playing_real ( given.get ( "loss" ) );
	setup.conditions.seed = static_cast < uint64_t > ( playing_whole ( given.get ( "seed" ) ) );

	return playing_begin ( at, &setup, out );

}

bool workshop::networking_begin ( network_play& of, const world::world& authored, const stock::list < code::module_entry >& modules, const network_setup& setup, stock::text& why ) {

	match::match_game game;

	networking_end ( of );
	of.told.clear ( );
	world::binary_write ( authored, game.world );
	game.authored = &authored;
	game.modules = modules;
	game.time = setup.time;
	game.layers = setup.layers;
	game.rules = setup.rules;
	game.presses = setup.presses;
	of.hub = stock::create < net::wire_hub > ( stock::memory_tag::NET );
	of.served = stock::create < match::hosted > ( stock::memory_tag::NET );
	of.setup = setup;
	of.steered = 0;
	of.now = 1000000000ll;
	of.ran = of.now;
	of.waited = 0;
	of.counted_sent = 0;
	of.counted_received = 0;
	of.picked = net::shot ( );

	if ( setup.first )
		play::sketches_share ( setup.first->sketches, of.served->play.sketches );

	if ( !match::hosted_open ( *of.served, game, setup.conditions, nullptr, of.hub, why ) ) {

		networking_end ( of );

		return false;

	}

	of.served->server.shots.on = true;

	for ( int32_t i = 0; i < setup.clients && i < PROJECT_PLAYERS_MOST; i++ ) {

		match::joined* guest = stock::create < match::joined > ( stock::memory_tag::NET );
		net::sim_settings conditions = setup.conditions;
		match::join_wish wish;

		wish.server = match::hosted_door ( *of.served );

		bool drawn = i > 0 || net::server_side_host ( of.served->server, wish.asked );

		if ( !drawn )
			why = stock::text ( "the system gave no random numbers" );

		of.guests.push ( guest );
		guest->play = i == 0 && setup.first ? setup.first : &guest->own;
		conditions.seed += 1 + i;

		if ( guest->play == &guest->own ) {

			guest->own.remembering = false;

			if ( setup.first ) {

				play::play_controls_share ( *setup.first, guest->own );
				play::sketches_share ( setup.first->sketches, guest->own.sketches );

			}

		}

		guest->play->sketches.server = &of.served->play.sketches;

		if ( !drawn || !match::joined_open ( *guest, game, conditions, wish, of.hub, of.now, why ) ) {

			networking_end ( of );

			return false;

		}

		guest->session.shots.on = true;
		guest->session.traced.on = true;
		guest->session.events.guesses.noting = true;

	}

	of.running = true;

	return true;

}

bool workshop::networking_tick ( network_play& of, const input::device_frame* held ) {

	if ( !of.running )
		return false;

	net::server_side& server = of.served->server;

	if ( !match::hosted_tick ( *of.served, of.now ) ) {

		if ( of.setup.first )
			of.setup.first->problem = server.problem;

		return false;

	}

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		match::joined& guest = *of.guests [ i ];

		match::joined_update ( guest, of.now, i == of.steered ? held : nullptr, held ? held->changes.window_start + held->changes.window_length - of.now : 0 );

		for ( const net::shot& one : server.shots.kept )
			if ( one.tick == server.tick )
				net::client_side_ask ( guest.session, one );

	}

	if ( of.recording )
		networking_record_tick ( of );

	of.ran = of.now;
	of.now += static_cast < int64_t > ( net::server_side_interval ( server ) * 1.0e9 );

	return true;

}

void workshop::networking_record ( network_play& of ) {

	of.tape = world::world_replay ( );
	of.tape.reels.resize ( of.guests.count ( ) + 1 );
	world::reel_start ( of.tape.reels [ 0 ], RECORDING_SERVER, *of.served->play.in );
	of.served->play.hearing.noting = true;

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		world::reel_start ( of.tape.reels [ i + 1 ], stock::writer ( ).add ( "player " ).number ( i + 1 ).get ( ), *of.guests [ i ]->play->in );
		of.guests [ i ]->play->hearing.noting = true;

	}

	of.recording = true;
	networking_record_tick ( of );

}

void workshop::networking_record_tick ( network_play& of ) {

	bool kept = play::recording_state ( of.tape.reels [ 0 ], of.served->play, of.served->server.tick );

	play::recording_marks ( of.tape, of.served->play );

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		match::joined& guest = *of.guests [ i ];

		if ( !guest.session.welcomed )
			continue;

		net::client_side_view_begin ( guest.session, 0.0 );
		kept = play::recording_state ( of.tape.reels [ i + 1 ], *guest.play, guest.session.tick ) && kept;
		net::client_side_view_end ( guest.session );

	}

	if ( !kept )
		networking_record_end ( of );

}

void workshop::networking_record_end ( network_play& of ) {

	of.recording = false;
	play::recording_end ( of.served->play );

	for ( match::joined* guest : of.guests )
		play::recording_end ( *guest->play );

	for ( int32_t i = of.tape.reels.count ( ) - 1; i >= 0; i-- )
		if ( world::reel_count ( of.tape.reels [ i ] ) == 0 )
			of.tape.reels.remove ( i );

}

int64_t workshop::networking_unread ( const network_play& of, int64_t until ) {

	if ( !of.running || of.guests [ of.steered ]->session.sampled_to == 0 )
		return until;

	return until - stock::max ( of.ran - of.guests [ of.steered ]->session.sampled_to, 0ll );

}

int64_t workshop::networking_now ( const network_play& of ) {

	return of.ran + of.waited;

}

bool workshop::networking_again ( network_play& of, const world::world& authored, const stock::list < code::module_entry >& modules, stock::text& why ) {

	network_setup setup = of.setup;

	return networking_begin ( of, authored, modules, setup, why );

}

void workshop::networking_keep_logs ( network_play& of ) {

	if ( !of.running )
		return;

	of.told.clear ( );
	of.told.push ( { stock::text ( "Server" ), of.served->play.telling.lines } );

	for ( int32_t i = 0; i < of.guests.count ( ); i++ )
		of.told.push ( { stock::writer ( ).add ( "Player " ).number ( i + 1 ).take ( ), of.guests [ i ]->play->telling.lines } );

}

void workshop::networking_share ( network_play& of, const world::world& authored ) {

	if ( of.served && of.served->play.in )
		world::assets_share ( authored, *of.served->play.in );

	for ( match::joined* guest : of.guests )
		if ( guest->play && guest->play->in )
			world::assets_share ( authored, *guest->play->in );

}

void workshop::networking_forget ( network_play& of, const stock::text& path ) {

	if ( of.served )
		play::perusing_forget ( of.served->play.keeping.files, path );

	for ( match::joined* guest : of.guests )
		if ( guest->play )
			play::perusing_forget ( guest->play->keeping.files, path );

}

void workshop::networking_end ( network_play& of ) {

	networking_keep_logs ( of );

	for ( match::joined* guest : of.guests ) {

		guest->play->sketches.server = nullptr;
		match::joined_close ( *guest, of.now );
		stock::destroy ( guest );

	}

	of.guests.clear ( );
	of.tape = world::world_replay ( );
	of.recording = false;

	if ( of.served ) {

		match::hosted_close ( *of.served, of.now );
		stock::destroy ( of.served );

	}

	if ( of.hub )
		stock::destroy ( of.hub );

	of.served = nullptr;
	of.hub = nullptr;
	of.running = false;

}

void workshop::networking_counts ( network_play& of, tools::profile_counts& into ) {

	if ( !of.running )
		return;

	int64_t sent = 0;
	int64_t received = 0;
	double rtt = 0.0;
	double loss = 0.0;
	int32_t measured = 0;

	for ( const net::link& one : of.served->server.link.links ) {

		sent += one.counters.sent_bytes + one.counters.sent_packets * PACKETS_WIRE_OVERHEAD;
		received += one.counters.received_bytes + one.counters.received_packets * PACKETS_WIRE_OVERHEAD;

	}

	for ( match::joined* guest : of.guests ) {

		const net::link* server = net::endpoint_link ( guest->session.link, 0 );

		into.corrections += static_cast < int32_t > ( guest->session.corrections );

		if ( !server || server->state != net::link_state::CONNECTED )
			continue;

		rtt += static_cast < double > ( net::rtt_value ( server->rtt ) );
		loss += server->rtt.loss;
		measured++;

	}

	into.links = net::server_side_clients ( of.served->server );
	into.sent += sent - of.counted_sent;
	into.received += received - of.counted_received;
	into.rtt = measured > 0 ? static_cast < int32_t > ( rtt / measured / 1000.0 ) : 0;
	into.loss = measured > 0 ? static_cast < int32_t > ( loss / measured * 10000.0 ) : 0;
	into.snapshot = of.served->server.last_snapshot;
	of.counted_sent = sent;
	of.counted_received = received;

}

int32_t workshop::networking_player ( const network_play& of, int32_t slot ) {

	for ( int32_t i = 0; i < of.guests.count ( ); i++ )
		if ( of.guests [ i ]->session.slot == slot )
			return i;

	return -1;

}

void workshop::networking_server ( const network_play& of, stock::writer& out ) {

	out.add ( "tick " ).number ( of.served->server.tick ).add ( ", " ).number ( net::server_side_clients ( of.served->server ) ).add ( " players, last snapshot " ).number ( of.served->server.last_snapshot ).add ( " bytes" );

	for ( const net::odd_timing& one : of.served->server.odd ) {

		out.add ( "; odd timing, " );
		net::habits_say ( one, out );

	}

}

stock::text workshop::networking_report ( const network_play& of ) {

	stock::writer out;

	if ( !of.running )
		return stock::text ( "no networked game is playing" );

	out.add ( "server " );
	networking_server ( of, out );

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		out.add ( "; player " ).number ( i + 1 ).letter ( ' ' );
		networking_describe ( *of.guests [ i ], out );

	}

	return out.take ( );

}

void workshop::networking_describe ( const match::joined& guest, stock::writer& out ) {

	const net::client_side& one = guest.session;
	const net::link* server = net::endpoint_link ( one.link, 0 );

	if ( !server || server->state != net::link_state::CONNECTED ) {

		out.add ( one.problem.empty ( ) ? "joining" : "stopped: " ).add ( one.problem );

		return;

	}

	out.add ( "rtt " ).fixed ( static_cast < double > ( net::rtt_value ( server->rtt ) ) / 1.0e6, 0 ).add ( " ms, loss " ).fixed ( server->rtt.loss * 100.0, 1 ).add ( "%, up " ).fixed ( server->rates.sent_rate / 1000.0, 1 ).add ( " KB/s, down " ).fixed ( server->rates.received_rate / 1000.0, 1 ).add ( " KB/s, " ).number ( one.corrections ).add ( one.corrections == 1 ? " correction" : " corrections" );

	if ( !one.peers.differs.empty ( ) )
		out.add ( ", its game differed in " ).add ( one.peers.differs );

}