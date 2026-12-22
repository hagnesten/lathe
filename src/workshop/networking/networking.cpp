#include "workshop/networking/networking.h"
#include "workshop/playing/playing.h"
#include "workshop/project/project.h"
#include "input/stamps/stamps.h"
#include "play/answering/answering.h"
#include "play/recording/recording.h"
#include "stock/math/scalar/scalar.h"
#include "world/binary/binary.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

workshop::network_play::~network_play ( ) {

	networking_end ( *this );

}

void workshop::networking_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > start;

	start.push ( actions_argument ( "clients", argument_kind::WHOLE, "How many players join the server", false, "2" ) );
	start.push ( actions_argument ( "delay", argument_kind::WHOLE, "Milliseconds added to every packet, each way", false, "0" ) );
	start.push ( actions_argument ( "jitter", argument_kind::WHOLE, "Up to this many milliseconds more or less on each packet", false, "0" ) );
	start.push ( actions_argument ( "loss", argument_kind::NUMBER, "The share of packets lost, 0 to 1", false, "0" ) );
	start.push ( actions_argument ( "seed", argument_kind::WHOLE, "The simulated network's random seed", false, "1" ) );
	start [ 0 ].least = 1.0;
	start [ 0 ].most = PROJECT_PLAYERS_MOST;
	start [ 1 ].least = 0.0;
	start [ 1 ].most = 5000.0;
	start [ 2 ].least = 0.0;
	start [ 2 ].most = 1000.0;
	start [ 3 ].least = 0.0;
	start [ 3 ].most = 1.0;

	action_definition made;

	made.journaled = false;
	made.name = stock::text ( "play_network" );
	made.title = stock::text ( "Play over the network" );
	made.description = stock::text ( "Starts the scene as a server with players that join it inside the editor, each with a game and a picture of their own, over an in-process network with the delay, jitter and loss given." );
	made.menu = stock::text ( "Play/Play over the network" );
	made.keywords = stock::text ( "multiplayer server client online lag simulate" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PLAY_WORLD;
	made.arguments = start;
	made.run = networking_open;
	actions_register ( registry, made, why );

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

	networking_end ( of );

	stock::list < uint8_t > bytes;

	world::binary_write ( authored, bytes );
	of.hub = stock::create < net::wire_hub > ( stock::memory_tag::NET );
	of.served = stock::create < play::play_state > ( stock::memory_tag::NET );
	of.server = stock::create < net::server_side > ( stock::memory_tag::NET );
	of.served->time = setup.time;
	of.setup = setup;
	of.steered = 0;
	of.now = 1000000000ll;
	of.waited = 0;
	of.counted_sent = 0;
	of.counted_received = 0;
	of.picked = net::shot ( );
	of.server->shots.on = true;

	if ( !play::play_open ( *of.served, bytes.data ( ), bytes.count ( ), modules, true ) ) {

		why = of.served->problem;
		networking_end ( of );

		return false;

	}

	net::server_settings serving;

	net::rules_serve ( setup.rules, serving );
	serving.simulate = setup.conditions.delay > 0 || setup.conditions.jitter > 0 || setup.conditions.loss > 0.0f;
	serving.conditions = setup.conditions;
	serving.moments = setup.time.moments;
	serving.moments.whole = setup.whole;

	if ( !net::server_side_open ( *of.server, *of.served->in, of.served->plan, serving, nullptr, of.hub, why ) ) {

		networking_end ( of );

		return false;

	}

	of.served->host.output.rewinder = of.server;
	of.served->host.output.ray_seen = net::server_side_ray_given;

	for ( int32_t i = 0; i < setup.clients && i < PROJECT_PLAYERS_MOST; i++ ) {

		network_guest* guest = stock::create < network_guest > ( stock::memory_tag::NET );
		net::client_settings joining;

		of.guests.push ( guest );
		guest->play = i == 0 && setup.first ? setup.first : &guest->own;

		if ( guest->play == &guest->own ) {

			guest->own.remembering = false;

			if ( setup.first ) {

				guest->own.controls = setup.first->controls;
				guest->own.controlled = setup.first->controlled;

			}

		}

		net::rules_join ( setup.rules, joining );
		joining.simulate = serving.simulate;
		joining.conditions = setup.conditions;
		joining.conditions.seed = setup.conditions.seed + 1 + i;
		guest->play->time = setup.time;

		if ( !play::play_open ( *guest->play, bytes.data ( ), bytes.count ( ), modules, true ) || !net::client_side_open ( guest->session, *guest->play->in, guest->play->plan, joining, net::endpoint_address ( of.server->link ), of.hub, of.now, why ) ) {

			if ( why.empty ( ) )
				why = guest->play->problem;

			networking_end ( of );

			return false;

		}

	}

	for ( network_guest* guest : of.guests ) {

		guest->session.shots.on = true;
		guest->session.rerunning = &guest->play->hearing.hushed;
		guest->play->host.output.rewinder = &guest->session;
		guest->play->host.output.ray_seen = net::client_side_ray_given;

	}

	of.running = true;

	return true;

}

bool workshop::networking_tick ( network_play& of, const input::device_frame* held ) {

	if ( !of.running )
		return false;

	play::hearing_pass ( of.served->hearing, of.server->tick + 1, play::hearing_moment::TICK );

	if ( !net::server_side_tick ( *of.server, of.now ) ) {

		if ( of.setup.first )
			of.setup.first->problem = of.server->problem;

		return false;

	}

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		network_guest& guest = *of.guests [ i ];
		network_hand hand;

		hand.play = guest.play;
		hand.held = i == of.steered ? held : nullptr;
		hand.ahead = held ? held->changes.window_start + held->changes.window_length - of.now : 0;
		net::client_side_update ( guest.session, of.now, { &hand, networking_sample } );
		guest.play->hearing.moment = play::hearing_moment::FRAME;
		play::hearing_tick ( guest.play->hearing, *guest.play->in, of.server->step );

		for ( const net::shot& one : of.server->shots.kept )
			if ( one.tick == of.server->tick )
				net::client_side_ask ( guest.session, one );

	}

	if ( of.recording )
		networking_record_tick ( of );

	of.now += static_cast < int64_t > ( of.server->step * 1.0e9 );

	return true;

}

void workshop::networking_record ( network_play& of ) {

	of.tape = world::world_replay ( );
	of.tape.reels.resize ( of.guests.count ( ) + 1 );
	world::reel_start ( of.tape.reels [ 0 ], RECORDING_SERVER, *of.served->in );
	of.served->hearing.noting = true;

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		world::reel_start ( of.tape.reels [ i + 1 ], stock::writer ( ).add ( "player " ).number ( i + 1 ).get ( ), *of.guests [ i ]->play->in );
		of.guests [ i ]->play->hearing.noting = true;

	}

	of.recording = true;
	networking_record_tick ( of );

}

void workshop::networking_record_tick ( network_play& of ) {

	bool kept = play::recording_state ( of.tape.reels [ 0 ], *of.served, of.server->tick );

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		network_guest& guest = *of.guests [ i ];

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
	play::recording_end ( *of.served );

	for ( network_guest* guest : of.guests )
		play::recording_end ( *guest->play );

	for ( int32_t i = of.tape.reels.count ( ) - 1; i >= 0; i-- )
		if ( world::reel_count ( of.tape.reels [ i ] ) == 0 )
			of.tape.reels.remove ( i );

}

void workshop::networking_sample ( void* given, int64_t start, int64_t length, lathe::input& out ) {

	network_hand& hand = *static_cast < network_hand* > ( given );
	input::device_frame frame;

	if ( hand.held ) {

		frame = *hand.held;
		input::stamps_window ( frame.changes, start + hand.ahead, length );

	}

	play::play_input ( *hand.play, &frame, out );
	hand.play->ticks++;
	play::hearing_begin ( hand.play->hearing, hand.play->ticks, play::hearing_moment::TICK );

}

int64_t workshop::networking_unread ( const network_play& of, int64_t until ) {

	if ( !of.running || of.guests [ of.steered ]->session.sampled_to == 0 )
		return until;

	int64_t last = of.now - static_cast < int64_t > ( of.server->step * 1.0e9 );

	return until - stock::max ( last - of.guests [ of.steered ]->session.sampled_to, 0ll );

}

bool workshop::networking_ahead ( network_play& of, network_guest& guest, const input::device_frame& held ) {

	net::client_side& session = guest.session;
	int64_t until = of.now + of.waited - static_cast < int64_t > ( of.server->step * 1.0e9 );
	int64_t real = held.changes.window_start + held.changes.window_length;
	input::device_frame frame = held;
	lathe::input given;

	if ( session.sampled_to == 0 || until <= session.sampled_to )
		return false;

	input::stamps_window ( frame.changes, session.sampled_to + real - until, until - session.sampled_to );

	if ( !play::answering_prepare ( *guest.play, frame, given ) )
		return false;

	net::client_side_give ( session, net::client_side_owned ( session ), given );
	session.seen_time = session.view_time;
	play::answering_run ( *guest.play );

	return true;

}

double workshop::networking_part ( const network_play& of, const network_guest& guest ) {

	double step = of.server->step * 1.0e9;

	return stock::clamp ( ( static_cast < double > ( of.now + of.waited - guest.session.next_at ) ) / step, 0.0, 1.0 );

}

bool workshop::networking_again ( network_play& of, const world::world& authored, const stock::list < code::module_entry >& modules, stock::text& why ) {

	network_setup setup = of.setup;

	return networking_begin ( of, authored, modules, setup, why );

}

void workshop::networking_end ( network_play& of ) {

	for ( network_guest* guest : of.guests ) {

		net::client_side_close ( guest->session, of.now );
		play::play_stop ( *guest->play );
		guest->play->host.output.rewinder = nullptr;
		guest->play->host.output.ray_seen = nullptr;
		stock::destroy ( guest );

	}

	of.guests.clear ( );
	of.tape = world::world_replay ( );
	of.recording = false;

	if ( of.server ) {

		net::server_side_close ( *of.server, of.now );
		stock::destroy ( of.server );

	}

	if ( of.served )
		stock::destroy ( of.served );

	if ( of.hub )
		stock::destroy ( of.hub );

	of.server = nullptr;
	of.served = nullptr;
	of.hub = nullptr;
	of.running = false;

}

void workshop::networking_counts ( network_play& of, tools::profile_counts& into ) {

	if ( !of.running || !of.server )
		return;

	int64_t sent = 0;
	int64_t received = 0;
	double rtt = 0.0;
	double loss = 0.0;
	int32_t measured = 0;

	for ( const net::link& one : of.server->link.links ) {

		sent += one.counters.sent_bytes + one.counters.sent_packets * PACKETS_WIRE_OVERHEAD;
		received += one.counters.received_bytes + one.counters.received_packets * PACKETS_WIRE_OVERHEAD;

	}

	for ( network_guest* guest : of.guests ) {

		const net::link* server = net::endpoint_link ( guest->session.link, 0 );

		into.corrections += static_cast < int32_t > ( guest->session.corrections );

		if ( !server || server->state != net::link_state::CONNECTED )
			continue;

		rtt += static_cast < double > ( net::rtt_value ( server->rtt ) );
		loss += server->rtt.loss;
		measured++;

	}

	into.links = net::server_side_clients ( *of.server );
	into.sent += sent - of.counted_sent;
	into.received += received - of.counted_received;
	into.rtt = measured > 0 ? static_cast < int32_t > ( rtt / measured / 1000.0 ) : 0;
	into.loss = measured > 0 ? static_cast < int32_t > ( loss / measured * 10000.0 ) : 0;
	into.snapshot = of.server->last_snapshot;
	of.counted_sent = sent;
	of.counted_received = received;

}

int32_t workshop::networking_player ( const network_play& of, int32_t slot ) {

	for ( int32_t i = 0; i < of.guests.count ( ); i++ )
		if ( of.guests [ i ]->session.slot == slot )
			return i;

	return -1;

}

stock::text workshop::networking_report ( const network_play& of ) {

	stock::writer out;

	if ( !of.running )
		return stock::text ( "no networked game is playing" );

	out.add ( "server tick " ).number ( of.server->tick ).add ( ", " ).number ( net::server_side_clients ( *of.server ) ).add ( " players, last snapshot " ).number ( of.server->last_snapshot ).add ( " bytes" );

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		out.add ( "; player " ).number ( i + 1 ).letter ( ' ' );
		networking_describe ( *of.guests [ i ], out );

	}

	return out.take ( );

}

void workshop::networking_describe ( const network_guest& guest, stock::writer& out ) {

	const net::client_side& one = guest.session;
	const net::link* server = net::endpoint_link ( one.link, 0 );

	if ( !server || server->state != net::link_state::CONNECTED ) {

		out.add ( one.problem.empty ( ) ? "joining" : "stopped: " ).add ( one.problem );

		return;

	}

	out.add ( "rtt " ).fixed ( static_cast < double > ( net::rtt_value ( server->rtt ) ) / 1.0e6, 0 ).add ( " ms, loss " ).fixed ( server->rtt.loss * 100.0, 1 ).add ( "%, up " ).fixed ( server->rates.sent_rate / 1000.0, 1 ).add ( " KB/s, down " ).fixed ( server->rates.received_rate / 1000.0, 1 ).add ( " KB/s, " ).number ( one.corrections ).add ( one.corrections == 1 ? " correction" : " corrections" );

}