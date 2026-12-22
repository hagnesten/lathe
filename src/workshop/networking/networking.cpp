#include "workshop/networking/networking.h"
#include "workshop/playing/playing.h"
#include "world/binary/binary.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

workshop::network_play::~network_play ( ) {

	networking_end ( *this );

}

void workshop::networking_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > start;
	stock::list < action_argument > step;
	stock::list < action_argument > none;

	start.push ( actions_argument ( "clients", argument_kind::WHOLE, "How many clients join the server, each with its own world", false, "2" ) );
	start.push ( actions_argument ( "delay", argument_kind::WHOLE, "Milliseconds added to every packet, each way", false, "0" ) );
	start.push ( actions_argument ( "jitter", argument_kind::WHOLE, "Up to this many milliseconds more or less on each packet", false, "0" ) );
	start.push ( actions_argument ( "loss", argument_kind::NUMBER, "The share of packets lost, 0 to 1", false, "0" ) );
	start.push ( actions_argument ( "seed", argument_kind::WHOLE, "The simulated network's random seed", false, "1" ) );
	start [ 0 ].least = 1.0;
	start [ 0 ].most = NETWORKING_CLIENTS_MOST;
	start [ 1 ].least = 0.0;
	start [ 1 ].most = 5000.0;
	start [ 2 ].least = 0.0;
	start [ 2 ].most = 1000.0;
	start [ 3 ].least = 0.0;
	start [ 3 ].most = 1.0;
	step.push ( actions_argument ( "ticks", argument_kind::WHOLE, "How many server ticks to run", false, "1" ) );
	step [ 0 ].least = 0.0;
	step [ 0 ].most = NETWORKING_TICKS_MOST;

	action_definition made;

	made.journaled = false;
	made.name = stock::text ( "play_network" );
	made.title = stock::text ( "Play over the network" );
	made.description = stock::text ( "Starts the scene as a server with clients that join it inside the editor, each with its own world, over an in-process network with the delay, jitter and loss given." );
	made.menu = stock::text ( "Play/Play over the network" );
	made.keywords = stock::text ( "multiplayer server client online lag simulate" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PLAY_WORLD;
	made.arguments = start;
	made.run = networking_start;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_network_step" );
	made.title = stock::text ( "Step the networked game" );
	made.description = stock::text ( "Runs the networked game for some server ticks and says how each connection is doing: round trip, loss, bytes a second each way, the last snapshot's size and the client's corrections." );
	made.menu = stock::text ( "Play/Step the networked game" );
	made.keywords = stock::text ( "tick advance stats rtt loss bandwidth" );
	made.arguments = step;
	made.run = networking_step;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_network_stop" );
	made.title = stock::text ( "Stop the networked game" );
	made.description = stock::text ( "Disconnects the clients and throws the server's and clients' worlds away." );
	made.menu = stock::text ( "Play/Stop the networked game" );
	made.keywords = stock::text ( "end quit disconnect" );
	made.arguments = none;
	made.run = networking_stop;
	actions_register ( registry, made, why );

}

bool workshop::networking_start ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network || !at.doc || !at.doc->in || !at.modules ) {

		out.message = stock::text ( "networked play needs the editor's play room" );

		return false;

	}

	network_setup setup;
	stock::text why;

	setup.clients = static_cast < int32_t > ( playing_whole ( given.get ( "clients" ) ) );
	setup.conditions.delay = playing_whole ( given.get ( "delay" ) ) * 1000000ll;
	setup.conditions.jitter = playing_whole ( given.get ( "jitter" ) ) * 1000000ll;
	setup.conditions.loss = playing_real ( given.get ( "loss" ) );
	setup.conditions.seed = static_cast < uint64_t > ( playing_whole ( given.get ( "seed" ) ) );

	if ( at.game )
		setup.time = at.game->time;

	if ( at.play )
		setup.whole = input::actions_whole ( at.play->controls );

	if ( !networking_begin ( *at.network, *at.doc->in, *at.modules, setup, why ) ) {

		out.message = why;

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "a server and " ).number ( at.network->guests.count ( ) ).add ( " clients play" ).get ( ) );

	return true;

}

bool workshop::networking_step ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network || !at.network->running ) {

		out.message = stock::text ( "no networked game is playing" );

		return false;

	}

	int64_t ticks = playing_whole ( given.get ( "ticks" ) );

	for ( int64_t i = 0; i < ticks; i++ ) {

		if ( !networking_tick ( *at.network ) ) {

			out.message = at.network->server->problem;

			return false;

		}

	}

	out.message = networking_report ( *at.network );
	out.value = playing_hash ( *at.network->served->in );

	return true;

}

bool workshop::networking_stop ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.network || !at.network->running ) {

		out.message = stock::text ( "no networked game is playing" );

		return false;

	}

	networking_end ( *at.network );
	out.message = stock::text ( "the networked game stopped" );

	return true;

}

bool workshop::networking_begin ( network_play& of, const world::world& authored, const stock::list < code::module_entry >& modules, const network_setup& setup, stock::text& why ) {

	networking_end ( of );

	stock::list < uint8_t > bytes;

	world::binary_write ( authored, bytes );
	of.hub = stock::create < net::wire_hub > ( stock::memory_tag::NET );
	of.served = stock::create < play::play_state > ( stock::memory_tag::NET );
	of.server = stock::create < net::server_side > ( stock::memory_tag::NET );
	of.served->time = setup.time;
	of.now = 1000000000ll;
	of.ticks = 0;
	of.counted_sent = 0;
	of.counted_received = 0;

	if ( !play::play_open ( *of.served, bytes.data ( ), bytes.count ( ), modules, true ) ) {

		why = of.served->problem;
		networking_end ( of );

		return false;

	}

	net::server_settings serving;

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

	for ( int32_t i = 0; i < setup.clients && i < NETWORKING_CLIENTS_MOST; i++ ) {

		network_guest* guest = stock::create < network_guest > ( stock::memory_tag::NET );
		net::client_settings joining;

		of.guests.push ( guest );
		joining.simulate = serving.simulate;
		joining.conditions = setup.conditions;
		joining.conditions.seed = setup.conditions.seed + 1 + i;
		guest->play.time = setup.time;

		if ( !play::play_open ( guest->play, bytes.data ( ), bytes.count ( ), modules, true ) || !net::client_side_open ( guest->session, *guest->play.in, guest->play.plan, joining, net::endpoint_address ( of.server->link ), of.hub, of.now, why ) ) {

			if ( why.empty ( ) )
				why = guest->play.problem;

			networking_end ( of );

			return false;

		}

	}

	of.running = true;

	return true;

}

bool workshop::networking_tick ( network_play& of ) {

	if ( !of.running )
		return false;

	if ( !net::server_side_tick ( *of.server, of.now ) )
		return false;

	for ( network_guest* guest : of.guests )
		net::client_side_update ( guest->session, of.now, nullptr );

	of.now += static_cast < int64_t > ( of.server->step * 1.0e9 );
	of.ticks++;

	return true;

}

void workshop::networking_frame ( network_play& of, int64_t now ) {

	if ( !of.running )
		return;

	int64_t step = static_cast < int64_t > ( of.server->step * 1.0e9 );

	if ( of.next == 0 || now - of.next > step * NETWORKING_FRAME_TICKS )
		of.next = now;

	for ( int32_t ran = 0; now >= of.next && ran < NETWORKING_FRAME_TICKS; ran++ ) {

		if ( !networking_tick ( of ) ) {

			of.running = false;

			return;

		}

		of.next += step > 0 ? step : 1;

	}

}

void workshop::networking_end ( network_play& of ) {

	for ( network_guest* guest : of.guests ) {

		net::client_side_close ( guest->session, of.now );
		stock::destroy ( guest );

	}

	of.guests.clear ( );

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
	of.next = 0;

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

stock::text workshop::networking_report ( const network_play& of ) {

	stock::writer out;

	if ( !of.running )
		return stock::text ( "no networked game is playing" );

	out.add ( "server tick " ).number ( of.server->tick ).add ( ", " ).number ( net::server_side_clients ( *of.server ) ).add ( " clients, last snapshot " ).number ( of.server->last_snapshot ).add ( " bytes" );

	for ( int32_t i = 0; i < of.guests.count ( ); i++ ) {

		const net::client_side& one = of.guests [ i ]->session;
		const net::link* server = net::endpoint_link ( one.link, 0 );

		out.add ( "; client " ).number ( i + 1 );

		if ( !server || server->state != net::link_state::CONNECTED ) {

			out.add ( one.problem.empty ( ) ? " not connected" : " stopped: " ).add ( one.problem );

			continue;

		}

		out.add ( " rtt " ).fixed ( static_cast < double > ( net::rtt_value ( server->rtt ) ) / 1.0e6, 1 ).add ( " ms, loss " ).fixed ( server->rtt.loss * 100.0, 1 ).add ( "%, sent " ).fixed ( server->rates.sent_rate / 1000.0, 1 ).add ( " KB/s, received " ).fixed ( server->rates.received_rate / 1000.0, 1 ).add ( " KB/s, snapshot " ).number ( one.replicas.last_size ).add ( " bytes, " ).number ( one.corrections ).add ( " corrections" );

	}

	return out.take ( );

}