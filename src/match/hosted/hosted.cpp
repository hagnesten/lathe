#include "match/hosted/hosted.h"
#include "net/sessions/ticking/ticking.h"
#include "os/time/clock/clock.h"
#include "world/assets/assets.h"
#include "world/patterns/patterns.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

match::hosted::~hosted ( ) {

	play::play_stop ( play );

}

bool match::hosted_open ( hosted& of, const match_game& game, const net::sim_settings& conditions, const os::net_address* at, net::wire_hub* hub, stock::text& why ) {

	of.play.time = game.time;
	of.play.layers = game.layers;
	of.play.remembering = false;

	if ( !play::play_open ( of.play, game.world.data ( ), game.world.count ( ), game.modules, game.fresh ) ) {

		why = of.play.problem;

		return false;

	}

	if ( game.authored ) {

		world::assets_share ( *game.authored, *of.play.in );
		world::patterns_share ( *game.authored, *of.play.in );

	}

	net::server_settings serving;

	net::rules_serve ( game.rules, serving );
	serving.password = game.password;
	serving.host_password = game.host_password;
	serving.root = game.root;
	serving.level = game.level;
	stock::bytes_copy ( serving.link.identity, game.identity, PACKETS_KEY_BYTES );
	serving.simulate = hosted_simulated ( conditions );
	serving.conditions = conditions;
	serving.speed = game.time.speed;
	serving.moments = game.time.moments;
	serving.moments.presses = game.presses;

	if ( !net::server_side_open ( of.server, *of.play.in, of.play.plan, serving, at, hub, why ) ) {

		play::play_stop ( of.play );

		return false;

	}

	of.next_at = 0;
	of.server.jobs = of.play.crew;
	of.play.host.output.rewinder = &of.server;
	of.play.host.output.parts_seen = net::server_side_parts_given;
	of.play.host.output.seat_ask = net::server_side_seat_ask;
	of.play.host.output.probe_seen = net::server_side_probe;

	return true;

}

bool match::hosted_tick ( hosted& of, int64_t now ) {

	play::hearing_begin ( of.play.hearing, of.server.tick + 1, play::hearing_moment::TICK );
	play::hearing_pass ( of.play.hearing, of.server.step );

	bool fine = net::server_side_tick ( of.server, now );

	play::staying_check ( of.play.staying, of.play.telling, *of.play.in, of.server.tick );
	play::play_told ( of.play );

	if ( !fine )
		of.play.problem = of.server.problem;

	return fine;

}

bool match::hosted_timed_tick ( hosted& of, int64_t now ) {

	int64_t began = os::clock_now ( );
	bool fine = hosted_tick ( of, now );
	double interval = net::server_side_interval ( of.server );
	double share = static_cast < double > ( os::clock_now ( ) - began ) / 1.0e9 / interval;
	double kept = stock::exp2 ( -interval / HOSTED_LOAD_HALF );

	hosted_list ( of );
	of.server.replicas.load = static_cast < float > ( of.server.replicas.load * kept + share * ( 1.0 - kept ) );

	return fine;

}

bool match::hosted_update ( hosted& of, int64_t now ) {

	double interval = net::server_side_interval ( of.server );

	if ( of.next_at == 0 || static_cast < double > ( now - of.next_at ) > interval * 1.0e9 * net::ticking_behind ( interval ) )
		of.next_at = now;

	for ( ; now >= of.next_at; of.next_at += static_cast < int64_t > ( net::server_side_interval ( of.server ) * 1.0e9 ) )
		if ( !hosted_timed_tick ( of, now ) )
			return false;

	return true;

}

bool match::hosted_relay ( const net::session_rules& rules, os::net_address& out, stock::text& why ) {

	if ( rules.relay.empty ( ) || !os::address_parse ( rules.relay.get ( ), out ) ) {

		why = rules.relay.empty ( ) ? stock::text ( "the project names no relay" ) : stock::writer ( ).add ( rules.relay ).add ( " is not the address of a relay" ).take ( );

		return false;

	}

	if ( out.port == 0 )
		out.port = HOSTED_RELAY_PORT;

	return true;

}

bool match::hosted_share ( hosted& of, const net::session_rules& rules, const stock::text& code, int64_t now, stock::text& why ) {

	os::net_address door = net::endpoint_address ( of.server.link );
	os::net_address relay;

	if ( !hosted_relay ( rules, relay, why ) )
		return false;

	if ( door.family != relay.family || ( os::address_is_loopback ( door ) && !os::address_is_loopback ( relay ) ) ) {

		why = stock::text ( "a game that listens only on this computer cannot be shared through a relay elsewhere" );

		return false;

	}

	return net::endpoint_offer ( of.server.link, relay, rules.relay_only > 0.0, code, now, why );

}

void match::hosted_list ( hosted& of ) {

	const net::server_settings& settings = of.server.settings;
	net::route& through = of.server.link.wire.through;
	net::relay_card made;

	if ( of.listed.empty ( ) && of.matches.empty ( ) ) {

		through.listed = false;

		return;

	}

	made.players = static_cast < uint16_t > ( net::server_side_clients ( of.server ) );
	made.most = static_cast < uint16_t > ( settings.players );
	made.locked = !settings.password.empty ( );
	made.kind = of.matches.empty ( ) ? 0 : stock::hash_bytes ( of.matches.get ( ), of.matches.size ( ) );
	made.name = of.listed;
	made.details = of.details;
	made.level = settings.level.name;
	net::routes_list ( through, of.server.replicas.catalog.hash, made );

}

os::net_address match::hosted_door ( const hosted& of ) {

	os::net_address door = net::endpoint_address ( of.server.link );

	return os::address_is_every ( door ) ? os::address_loopback ( door.family, door.port ) : door;

}

void match::hosted_close ( hosted& of, int64_t now ) {

	net::server_side_close ( of.server, now );
	of.server.jobs = nullptr;
	of.play.host.output.rewinder = nullptr;
	of.play.host.output.parts_seen = nullptr;
	of.play.host.output.seat_ask = nullptr;
	of.play.host.output.probe_seen = nullptr;
	play::play_stop ( of.play );

}

bool match::hosted_simulated ( const net::sim_settings& conditions ) {

	return conditions.delay > 0 || conditions.jitter > 0 || conditions.loss > 0.0f;

}