#include "match/online/online.h"
#include "net/sessions/ticking/ticking.h"
#include "play/answering/answering.h"
#include "os/time/clock/clock.h"
#include "world/assets/assets.h"
#include "world/patterns/patterns.h"
#include "world/resources/resources.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

match::online::~online ( ) {

	online_drop ( *this, os::clock_now ( ) );

}

void match::online_listen ( online& of, play::play_state& play ) {

	play.host.output.party = &of;
	play.host.output.online_ask = online_hear;
	play.host.output.online_code = online_code;
	play.host.output.online_listings = online_listings;
	play.host.output.online_speaking = online_speaking;

}

void match::online_hear ( void* given, const lathe::online_request& one ) {

	online& of = *static_cast < online* > ( given );

	if ( one.act == lathe::online_act::STEADY ) {

		of.steady = stock::max ( one.delay, 0 ) / 1000.0;

		if ( of.player )
			of.player->session.settings.delay_chosen = of.steady;

		return;

	}

	if ( one.act == lathe::online_act::METER ) {

		of.metered = one.shown;

		return;

	}

	if ( one.act == lathe::online_act::TALK )
		return voices_talk ( of.talk, one.shown );

	if ( one.act == lathe::online_act::MUTE ) {

		if ( of.player )
			play::speakers_mute ( of.player->play->hearing.speakers, one.slot, one.shown );

		return;

	}

	if ( one.act == lathe::online_act::SHARE ) {

		of.shared = true;

		return;

	}

	if ( one.act == lathe::online_act::LIST ) {

		of.listed = stock::text ( one.name ? one.name : "" );
		of.details = stock::text ( one.details ? one.details : "" );
		of.shared = of.shared || !of.listed.empty ( );

		return;

	}

	if ( one.act == lathe::online_act::BROWSE ) {

		of.browsing = one.shown;

		if ( of.lobby.state == net::lobby_state::FAILED )
			net::lobby_close ( of.lobby );

		return;

	}

	if ( one.act == lathe::online_act::SEEK ) {

		of.seeking = one.wish != nullptr;
		net::lobby_close ( of.lobby );

		if ( one.wish )
			online_seek ( of, *one.wish );

		return;

	}

	online_wish& wish = of.wish;

	wish.asked = true;
	wish.act = one.act;
	wish.address = stock::text ( one.address ? one.address : "" );
	wish.password = stock::text ( one.password ? one.password : "" );
	wish.port = one.port;
	wish.only_here = one.only_here;
	wish.level = stock::text ( one.level ? one.level : "" );

}

const char* match::online_code ( void* given ) {

	return static_cast < online* > ( given )->code.get ( );

}

bool match::online_speaking ( void* given, int32_t slot ) {

	const online& of = *static_cast < online* > ( given );

	return of.player && voices_speaking ( of.talk, *of.player, slot );

}

int32_t match::online_listings ( void* given, const lathe::listing** out ) {

	const stock::list < lathe::listing >& listings = static_cast < online* > ( given )->listings;

	*out = listings.data ( );

	return listings.count ( );

}

void match::online_seek ( online& of, const lathe::match_wish& wish ) {

	stock::text kind ( wish.kind ? wish.kind : "" );
	stock::text group ( wish.group ? wish.group : "" );
	net::relay_wish& made = of.sought;

	made.kind = stock::hash_bytes ( kind.get ( ), kind.size ( ) );
	made.players = static_cast < uint8_t > ( stock::clamp ( wish.players, 2, 255 ) );
	made.skill = wish.skill;
	made.reach = static_cast < uint32_t > ( stock::max ( wish.reach, 0 ) );
	made.group = group.empty ( ) ? 0 : stock::hash_bytes ( group.get ( ), group.size ( ) );
	made.group_players = static_cast < uint8_t > ( group.empty ( ) ? 1 : stock::clamp ( wish.group_players, 1, static_cast < int32_t > ( made.players ) ) );
	made.may_host = wish.may_host;
	of.sought_level = stock::text ( wish.level ? wish.level : "" );

}

void match::online_lobby_open ( online& of, bool seeking, int64_t now ) {

	net::net_catalog own;
	os::net_address relay;
	stock::text why;

	net::catalog_build ( of.alone->in->types, own );

	if ( !hosted_relay ( of.game.rules, relay, why ) )
		net::lobby_fail ( of.lobby, why.get ( ) );
	else if ( seeking )
		net::lobby_seek ( of.lobby, relay, own.hash, of.sought, now );
	else
		net::lobby_look ( of.lobby, relay, own.hash, now );

}

void match::online_matched ( online& of ) {

	of.seeking = false;
	of.wish = online_wish ( );
	of.wish.asked = true;
	of.wish.act = of.lobby.hosting ? lathe::online_act::HOST : lathe::online_act::JOIN;
	of.wish.address = of.lobby.code;
	of.wish.port = 0;
	of.wish.only_here = os::address_is_loopback ( of.lobby.relay );
	of.wish.level = of.lobby.hosting ? of.sought_level : stock::text ( );
	of.shared = of.lobby.hosting;
	of.reserved = of.lobby.code;

}

void match::online_lobby ( online& of, int64_t now ) {

	bool free = !of.player && !of.fetch && of.alone->in;
	bool seeking = free && of.seeking;
	bool shown = seeking || ( free && of.browsing );
	net::lobby_state before = of.lobby.state;
	int32_t waiting = of.lobby.waiting;

	if ( !shown || before == net::lobby_state::MATCHED || ( seeking && ( before == net::lobby_state::LOOKING || before == net::lobby_state::LISTED ) ) )
		net::lobby_close ( of.lobby );

	if ( shown && of.lobby.state == net::lobby_state::CLOSED )
		online_lobby_open ( of, seeking, now );

	net::lobby_update ( of.lobby, now );

	if ( of.lobby.state == net::lobby_state::MATCHED )
		online_matched ( of );

	if ( of.lobby.state == net::lobby_state::FAILED && of.lobby.state != before ) {

		of.problem = of.lobby.problem;
		of.seeking = false;

	}

	if ( of.lobby.state != before || of.lobby.waiting != waiting )
		online_tell ( of );

	of.listings.clear ( );

	for ( const net::relay_card& one : of.lobby.found ) {

		lathe::listing& made = of.listings.emplace ( );

		made.code = one.code;
		made.name = one.name.get ( );
		made.details = one.details.get ( );
		made.level = one.level.get ( );
		made.players = one.players;
		made.most = one.most;
		made.locked = one.locked;

	}

}

void match::online_share ( online& of, int64_t now ) {

	net::route& through = of.served->server.link.wire.through;
	bool told = !of.code.empty ( );

	if ( of.shared && through.state == net::route_state::OFF )
		of.shared = hosted_share ( *of.served, of.going.rules, of.reserved, now, of.problem );

	if ( through.state == net::route_state::FAILED && of.shared ) {

		of.problem = stock::text ( net::notes_refusal_name ( through.refusal ) );
		of.shared = false;
		through = net::route ( );

	}

	of.served->listed = of.listed;
	of.served->details = of.details;

	if ( through.state == net::route_state::OPEN && !told )
		net::notes_code_say ( through.code, of.code );

}

bool match::online_host ( online& of, const os::net_address& at, int64_t now ) {

	join_wish own;

	bool shared = of.shared;
	stock::text listed = of.listed;
	stock::text reserved = of.reserved;

	online_leave ( of, lathe::NETWORK_END_LEFT, now );
	of.shared = shared;
	of.listed = listed;
	of.reserved = reserved;
	of.served = stock::create < hosted > ( stock::memory_tag::NET );
	own.password = of.going.password;
	stock::bytes_copy ( own.asked.level, of.going.level.hash, SHA256_SIZE );

	if ( hosted_open ( *of.served, of.going, net::sim_settings ( ), &at, nullptr, of.problem ) ) {

		own.server = hosted_door ( *of.served );

		if ( net::server_side_host ( of.served->server, own.asked ) && online_join ( of, own, now ) )
			return true;

	}

	online_leave ( of, lathe::NETWORK_END_FAILED, now );

	return false;

}

bool match::online_join ( online& of, const join_wish& wish, int64_t now ) {

	if ( of.player || of.fetch )
		online_leave ( of, lathe::NETWORK_END_LEFT, now );

	of.problem = stock::text ( );
	of.door = wish;

	if ( !online_connect ( of, now ) ) {

		online_leave ( of, lathe::NETWORK_END_FAILED, now );

		return false;

	}

	of.ended = lathe::NETWORK_END_NONE;
	online_tell ( of );

	return true;

}

bool match::online_level ( online& of, const net::level_pack& level ) {

	of.going = of.game;
	of.going.level = level;

	return level.files.empty ( ) || ( of.load && of.load ( of.given, net::levels_scene ( level.name ), of.going.world, of.problem ) );

}

bool match::online_offered ( online& of, int64_t now ) {

	net::client_side& session = of.player->session;

	if ( session.ended != net::link_end::OTHER_LEVEL )
		return false;

	of.offered = stock::move ( session.level );
	of.missing.clear ( );

	bool fits = level_check ( of.game.root, of.offered, of.missing, of.problem );
	bool asks = fits && ( of.tried_level || of.playing || !of.missing.empty ( ) );

	of.tried_level = true;

	if ( !fits )
		of.missing.clear ( );

	if ( !fits || asks || !online_level ( of, of.offered ) ) {

		online_leave ( of, asks ? lathe::NETWORK_END_LEVEL : lathe::NETWORK_END_FAILED, now );

		return true;

	}

	joined_close ( *of.player, now );
	stock::destroy ( of.player );
	of.player = nullptr;
	stock::bytes_copy ( of.door.asked.level, of.offered.hash, SHA256_SIZE );

	if ( !online_connect ( of, now ) )
		online_leave ( of, lathe::NETWORK_END_FAILED, now );

	return true;

}

void match::online_fetch ( online& of, int64_t now ) {

	if ( of.offered.files.empty ( ) || of.player || of.fetch )
		return;

	net::link_settings linking;

	stock::bytes_copy ( linking.server_key, of.door.key, PACKETS_KEY_BYTES );
	linking.code = of.door.code;
	of.fetch = stock::create < net::level_fetch > ( stock::memory_tag::NET );
	of.fetch->wanted = of.offered;
	of.fetch->missing = of.missing;
	of.fetch->password = of.door.password;
	of.fetch->root = of.game.root;
	of.ended = lathe::NETWORK_END_NONE;

	if ( level_mark ( of.game.root, of.offered.name ) )
		net::fetching_open ( *of.fetch, linking, of.door.server, nullptr, now );
	else
		net::fetching_fail ( *of.fetch, stock::text ( "the game's levels folder cannot be written to" ) );

}

void match::online_fetching ( online& of, int64_t now ) {

	net::level_fetch& from = *of.fetch;

	net::fetching_update ( from, now );

	if ( from.state == net::fetch_state::FAILED ) {

		of.problem = from.problem;
		online_leave ( of, from.ended == net::link_end::NONE ? lathe::NETWORK_END_FAILED : online_end_of ( from.ended ), now );

		return;

	}

	online_tell ( of );

	if ( from.state != net::fetch_state::DONE )
		return;

	join_wish door = of.door;

	stock::destroy ( of.fetch );
	of.fetch = nullptr;
	of.missing.clear ( );
	stock::bytes_copy ( door.asked.level, of.offered.hash, SHA256_SIZE );

	if ( online_level ( of, of.offered ) ) {

		online_join ( of, door, now );

		return;

	}

	of.ended = lathe::NETWORK_END_FAILED;
	online_tell ( of );

}

bool match::online_connect ( online& of, int64_t now ) {

	of.player = stock::create < joined > ( stock::memory_tag::NET );
	of.tried_at = now;

	play::play_state& own = of.player->own;

	own.remembering = false;
	own.aloud = of.alone->aloud;
	own.minding.owner = &play::minding_of ( *of.alone );
	play::play_controls_share ( *of.alone, own );
	play::sketches_share ( of.alone->sketches, own.sketches );

	if ( of.dress )
		of.dress ( of.given, own );

	online_listen ( of, own );

	if ( !joined_open ( *of.player, of.going, net::sim_settings ( ), of.door, nullptr, now, of.problem ) )
		return false;

	of.player->session.settings.delay_chosen = of.steady;
	of.measured.previous = 0;

	return true;

}

bool match::online_return ( online& of, lathe::network_end why, int64_t now ) {

	bool closed = why == lathe::NETWORK_END_CLOSED;
	bool again = of.before != nullptr;
	bool heirless = !again && !of.player->session.next.known && of.player->session.heir.copy.tick < 0;

	if ( !of.playing || of.served || ( why != lathe::NETWORK_END_LOST && !closed ) || ( closed && heirless ) || ( again && now >= of.give_up ) )
		return false;

	if ( again ) {

		joined_close ( *of.player, now );
		stock::destroy ( of.player );

	} else {

		online_wait ( of, now );

	}

	if ( ( closed || again ) && of.before->session.heir.copy.tick >= 0 )
		return online_take_over ( of, closed, now );

	if ( closed )
		of.door = of.next;
	else if ( again && of.next.server.family != os::address_family::NONE )
		stock::swap ( of.door, of.next );

	return online_connect ( of, now );

}

void match::online_wait ( online& of, int64_t now ) {

	const net::client_side& session = of.player->session;
	uint8_t* cell = world::resource_add ( *of.player->play->in, of.player->play->in->types.network );

	of.door.asked.returning = true;
	stock::bytes_copy ( of.door.asked.ticket, session.ticket, SEATING_TICKET_BYTES );
	of.next = of.door;
	of.next.server = session.next.known ? session.next.address : os::net_address ( );
	of.next.code = stock::text ( );
	stock::bytes_copy ( of.next.key, session.next.key, PACKETS_KEY_BYTES );
	of.before = of.player;
	of.player = nullptr;
	of.give_up = now + static_cast < int64_t > ( of.game.rules.held * 1.0e9 );
	cell [ __builtin_offsetof ( lathe::network, joining ) ] = 1;

}

bool match::online_take_over ( online& of, bool left, int64_t now ) {

	net::heir_keeping& kept = of.before->session.heir;
	match_game going = of.going;
	os::net_address at = kept.at;

	net::heirs_world ( kept.copy, going.world );
	going.fresh = false;
	going.password = of.door.password;
	stock::bytes_copy ( going.identity, kept.secret, PACKETS_KEY_BYTES );
	os::udp_close ( kept.place );
	of.served = stock::create < hosted > ( stock::memory_tag::NET );

	if ( !hosted_open ( *of.served, going, net::sim_settings ( ), &at, nullptr, of.problem ) )
		return false;

	net::server_side_resume ( of.served->server, kept.copy, of.before->session.slot, left, now );
	of.door.server = hosted_door ( *of.served );
	of.door.code = stock::text ( );
	stock::bytes_zero ( of.door.key, PACKETS_KEY_BYTES );

	return online_connect ( of, now );

}

void match::online_leave ( online& of, lathe::network_end why, int64_t now ) {

	bool played = of.playing;

	if ( !of.player && !of.served && !of.before && !of.fetch )
		return;

	online_drop ( of, now );
	of.ended = why;

	if ( played && !play::play_open ( *of.alone, of.game.world.data ( ), of.game.world.count ( ), of.game.modules, true ) )
		of.problem = of.alone->problem;
	else if ( played && of.game.authored ) {

		world::assets_share ( *of.game.authored, *of.alone->in );
		world::patterns_share ( *of.game.authored, *of.alone->in );

	}

	online_tell ( of );

}

void match::online_update ( online& of, int64_t now, const input::device_frame* held ) {

	online_grant ( of, now );
	online_lobby ( of, now );

	if ( of.served && !hosted_update ( *of.served, now ) ) {

		of.problem = of.served->play.problem;
		online_leave ( of, lathe::NETWORK_END_FAILED, now );

	}

	if ( of.served )
		online_share ( of, now );

	if ( of.fetch )
		online_fetching ( of, now );

	if ( !of.player )
		return;

	joined_update ( *of.player, now, of.playing && !of.before ? held : nullptr, 0 );
	metering_frame ( of.measured, of.player->session, now );
	voices_play ( *of.player, now );

	if ( !voices_send ( of.talk, of.player->session, now ) )
		of.problem = stock::text ( "no microphone could be opened, so nobody hears this player talk" );

	if ( !of.player->session.peers.differs.empty ( ) ) {

		of.problem = stock::writer ( ).add ( "this computer ran the game differently and was sent the server's again; what differed: " ).add ( of.player->session.peers.differs ).take ( );
		of.player->session.peers.differs = stock::text ( );

	}

	lathe::network_end why = lathe::NETWORK_END_NONE;
	bool other_way = of.before && !of.served && ( of.next.server.family != os::address_family::NONE || of.before->session.heir.copy.tick >= 0 );

	if ( other_way && !of.player->session.welcomed && now - of.tried_at >= ONLINE_HEIR_WAIT && online_return ( of, lathe::NETWORK_END_LOST, now ) )
		return;

	if ( online_over ( of, why ) ) {

		if ( online_offered ( of, now ) || online_return ( of, why, now ) )
			return;

		if ( of.player && of.problem.empty ( ) )
			of.problem = of.player->session.problem;

		online_leave ( of, why, now );

		return;

	}

	if ( ( of.playing && !of.before ) || !net::client_side_ready ( of.player->session ) )
		return;

	if ( of.before )
		stock::destroy ( of.before );
	else
		play::play_stop ( *of.alone );

	of.before = nullptr;
	of.playing = true;

}

void match::online_grant ( online& of, int64_t now ) {

	online_wish wish = of.wish;
	os::net_address at = wish.only_here ? os::address_loopback ( os::address_family::V4, 0 ) : os::address_every ( os::address_family::V4, 0 );

	of.wish = online_wish ( );

	if ( !wish.asked )
		return;

	if ( wish.act == lathe::online_act::LEAVE ) {

		online_leave ( of, lathe::NETWORK_END_LEFT, now );

		return;

	}

	if ( wish.act == lathe::online_act::FETCH ) {

		online_fetch ( of, now );

		return;

	}

	bool hosting = wish.act == lathe::online_act::HOST;
	char letters [ NOTES_CODE_LETTERS + 1 ] = { };
	int32_t mark = wish.address.find ( "#" );
	uint8_t key [ PACKETS_KEY_BYTES ] = { };
	bool keyed = mark < 0 || net::handshake_key_read ( wish.address.get ( ) + mark + 1, key );

	if ( mark >= 0 )
		wish.address = wish.address.part ( 0, mark );

	bool coded = !hosting && net::notes_code_read ( wish.address.get ( ), letters );
	bool fine = hosting ? wish.port >= 0 && wish.port <= 65535 : coded ? hosted_relay ( of.game.rules, at, of.problem ) : os::address_parse ( wish.address.get ( ), at );

	if ( !fine || !keyed ) {

		if ( !keyed )
			of.problem = stock::text ( "what stands behind # is not the key of a server, which has 64 digits" );
		else if ( !coded )
			of.problem = hosting ? stock::writer ( ).number ( wish.port ).add ( " is not a port" ).take ( ) : stock::writer ( ).add ( wish.address ).add ( " is neither an address nor a join code" ).take ( );

		of.ended = lathe::NETWORK_END_FAILED;
		online_tell ( of );

		return;

	}

	net::level_pack level;

	of.missing.clear ( );
	of.offered = net::level_pack ( );
	of.tried_level = false;

	if ( ( !wish.level.empty ( ) && !level_make ( of.game.root, wish.level, level, of.problem ) ) || !online_level ( of, level ) ) {

		of.ended = lathe::NETWORK_END_FAILED;
		online_tell ( of );

		return;

	}

	if ( hosting ) {

		at.port = static_cast < uint16_t > ( wish.port );
		of.going.password = wish.password;
		online_host ( of, at, now );

		return;

	}

	if ( at.port == 0 )
		at.port = LATHE_ONLINE_PORT;

	join_wish asked;

	asked.server = at;
	asked.code = stock::text ( letters );
	stock::bytes_copy ( asked.key, key, PACKETS_KEY_BYTES );
	asked.password = wish.password;
	asked.asked.watching = wish.act == lathe::online_act::WATCH;
	online_join ( of, asked, now );

}

bool match::online_over ( const online& of, lathe::network_end& why ) {

	const net::client_side& session = of.player->session;

	if ( session.refused )
		why = lathe::NETWORK_END_VERSION;
	else if ( session.ended != net::link_end::NONE )
		why = online_end_of ( session.ended );
	else if ( !of.player->play->problem.empty ( ) || ( session.welcomed && !session.problem.empty ( ) ) )
		why = lathe::NETWORK_END_FAILED;

	return why != lathe::NETWORK_END_NONE;

}

void match::online_tell ( online& of ) {

	net::network_facts facts;

	if ( of.playing || !of.alone->in )
		return;

	facts.joining = of.player || of.fetch;
	facts.ended = of.ended;
	facts.lobby = static_cast < uint32_t > ( of.lobby.state );
	facts.waiting = of.lobby.waiting;
	facts.level_files = of.missing.count ( );

	for ( int32_t one : of.missing )
		facts.level_bytes += of.offered.files [ one ].size;

	facts.level_got = of.fetch ? net::fetching_got ( *of.fetch ) : 0;
	net::ticking_network ( *of.alone->in, facts );

}

play::play_state& match::online_shown ( online& of ) {

	return of.before ? *of.before->play : of.playing ? *of.player->play : *of.alone;

}

const world::smoothing* match::online_smooth ( online& of ) {

	return of.playing && !( of.before ? of.before : of.player )->session.peers.on ? nullptr : &online_shown ( of ).smooth;

}

int64_t match::online_unread ( const online& of, int64_t now ) {

	return of.before ? now : of.player->session.sampled_to;

}

void match::online_presses ( const online& of, play::delay_watch& presses, int64_t began, int64_t ended ) {

	if ( of.playing && !of.before )
		joined_presses ( *of.player, presses, of.player->session.sampled_to, began, ended );

}

bool match::online_view_begin ( online& of, const input::device_frame& held, int64_t now ) {

	if ( of.before )
		return false;

	if ( !of.playing )
		return play::answering_begin ( *of.alone, held );

	bool ahead = joined_ahead ( *of.player, held, now );

	net::client_side_view_begin ( of.player->session, joined_part ( *of.player, now ) );

	return ahead;

}

void match::online_view_end ( online& of, bool ahead ) {

	if ( of.playing && !of.before )
		net::client_side_view_end ( of.player->session );

	if ( ahead )
		play::answering_end ( online_shown ( of ) );

}

void match::online_drop ( online& of, int64_t now ) {

	if ( of.player ) {

		joined_close ( *of.player, now );
		stock::destroy ( of.player );

	}

	if ( of.served ) {

		hosted_close ( *of.served, now );
		stock::destroy ( of.served );

	}

	if ( of.before )
		stock::destroy ( of.before );

	if ( of.fetch ) {

		net::endpoint_close ( of.fetch->link, now );
		stock::destroy ( of.fetch );

	}

	voices_stop ( of.talk );
	of.fetch = nullptr;
	of.player = nullptr;
	of.before = nullptr;
	of.served = nullptr;
	of.playing = false;
	of.shared = false;
	of.listed = stock::text ( );
	of.reserved = stock::text ( );
	of.code = stock::text ( );
	of.measured = meter ( );

}

lathe::network_end match::online_end_of ( net::link_end why ) {

	switch ( why ) {

		case net::link_end::NONE:
			return lathe::NETWORK_END_NONE;

		case net::link_end::CLOSED:
			return lathe::NETWORK_END_LEFT;

		case net::link_end::DISCONNECTED:
			return lathe::NETWORK_END_CLOSED;

		case net::link_end::DENIED_FULL:
			return lathe::NETWORK_END_FULL;

		case net::link_end::DENIED_VERSION:
			return lathe::NETWORK_END_VERSION;

		case net::link_end::WRONG_PASSWORD:
			return lathe::NETWORK_END_PASSWORD;

		case net::link_end::REMOVED:
			return lathe::NETWORK_END_REMOVED;

		case net::link_end::OTHER_LEVEL:
			return lathe::NETWORK_END_LEVEL;

		case net::link_end::WRONG_CODE:
			return lathe::NETWORK_END_CODE;

		case net::link_end::WRONG_SERVER:
			return lathe::NETWORK_END_STRANGER;

		case net::link_end::TIMED_OUT:
			break;

	}

	return lathe::NETWORK_END_LOST;

}