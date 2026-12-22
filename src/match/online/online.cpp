#include "match/online/online.h"
#include "net/sessions/ticking/ticking.h"
#include "play/answering/answering.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"

match::online::~online ( ) {

	online_drop ( *this, os::clock_now ( ) );

}

void match::online_listen ( online& of, play::play_state& play ) {

	play.host.output.party = &of;
	play.host.output.online_ask = online_hear;

}

void match::online_hear ( void* given, const lathe::online_request& one ) {

	online_wish& wish = static_cast < online* > ( given )->wish;

	wish.asked = true;
	wish.act = one.act;
	wish.address = stock::text ( one.address ? one.address : "" );
	wish.port = one.port;
	wish.only_here = one.only_here;

}

bool match::online_host ( online& of, const os::net_address& at, int64_t now ) {

	online_leave ( of, lathe::NETWORK_END_LEFT, now );
	of.served = stock::create < hosted > ( stock::memory_tag::NET );

	if ( hosted_open ( *of.served, of.game, net::sim_settings ( ), &at, nullptr, of.problem ) && online_join ( of, hosted_door ( *of.served ), now ) )
		return true;

	online_leave ( of, lathe::NETWORK_END_FAILED, now );

	return false;

}

bool match::online_join ( online& of, const os::net_address& server, int64_t now ) {

	if ( of.player )
		online_leave ( of, lathe::NETWORK_END_LEFT, now );

	of.problem = stock::text ( );
	of.player = stock::create < joined > ( stock::memory_tag::NET );

	of.player->own.remembering = false;
	of.player->own.aloud = of.alone->aloud;
	of.player->own.controls = of.alone->controls;
	of.player->own.controlled = of.alone->controlled;

	if ( of.dress )
		of.dress ( of.given, of.player->own );

	if ( !joined_open ( *of.player, of.game, net::sim_settings ( ), server, nullptr, now, of.problem ) ) {

		online_leave ( of, lathe::NETWORK_END_FAILED, now );

		return false;

	}

	online_listen ( of, of.player->own );
	of.ended = lathe::NETWORK_END_NONE;
	online_tell ( of );

	return true;

}

void match::online_leave ( online& of, lathe::network_end why, int64_t now ) {

	bool played = of.playing;

	if ( !of.player && !of.served )
		return;

	online_drop ( of, now );
	of.ended = why;

	if ( played && !play::play_open ( *of.alone, of.game.world.data ( ), of.game.world.count ( ), of.game.modules, true ) )
		of.problem = of.alone->problem;

	online_tell ( of );

}

void match::online_update ( online& of, int64_t now, const input::device_frame* held ) {

	online_grant ( of, now );

	if ( of.served && !hosted_update ( *of.served, now ) ) {

		of.problem = of.served->play.problem;
		online_leave ( of, lathe::NETWORK_END_FAILED, now );

	}

	if ( !of.player )
		return;

	joined_update ( *of.player, now, of.playing ? held : nullptr, 0 );

	lathe::network_end why = lathe::NETWORK_END_NONE;

	if ( online_over ( of, why ) ) {

		of.problem = of.player->session.problem;
		online_leave ( of, why, now );

		return;

	}

	if ( of.playing || !of.player->session.welcomed || of.player->session.replicas.snapshots == 0 )
		return;

	of.playing = true;
	play::play_stop ( *of.alone );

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

	bool hosting = wish.act == lathe::online_act::HOST;
	bool fine = hosting ? wish.port >= 0 && wish.port <= 65535 : os::address_parse ( wish.address.get ( ), at );

	if ( !fine ) {

		of.problem = hosting ? stock::writer ( ).number ( wish.port ).add ( " is not a port" ).take ( ) : stock::writer ( ).add ( wish.address ).add ( " is not an address" ).take ( );
		of.ended = lathe::NETWORK_END_FAILED;
		online_tell ( of );

		return;

	}

	if ( hosting ) {

		at.port = static_cast < uint16_t > ( wish.port );
		online_host ( of, at, now );

		return;

	}

	if ( at.port == 0 )
		at.port = LATHE_ONLINE_PORT;

	online_join ( of, at, now );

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

	facts.joining = of.player != nullptr;
	facts.ended = of.ended;
	net::ticking_network ( *of.alone->in, facts );

}

play::play_state& match::online_shown ( online& of ) {

	return of.playing ? *of.player->play : *of.alone;

}

bool match::online_view_begin ( online& of, const input::device_frame& held, int64_t now ) {

	if ( !of.playing )
		return play::answering_begin ( *of.alone, held );

	bool ahead = joined_ahead ( *of.player, held, now );

	net::client_side_view_begin ( of.player->session, joined_part ( *of.player, now ) );

	return ahead;

}

void match::online_view_end ( online& of, bool ahead ) {

	if ( of.playing )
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

	of.player = nullptr;
	of.served = nullptr;
	of.playing = false;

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

		case net::link_end::WRONG_SERVER:
			return lathe::NETWORK_END_STRANGER;

		case net::link_end::TIMED_OUT:
			break;

	}

	return lathe::NETWORK_END_LOST;

}