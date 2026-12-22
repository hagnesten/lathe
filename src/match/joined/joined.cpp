#include "match/joined/joined.h"
#include "input/stamps/stamps.h"
#include "play/answering/answering.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/assets/assets.h"
#include "world/patterns/patterns.h"

match::joined::~joined ( ) {

	play::play_stop ( own );

}

bool match::joined_open ( joined& of, const match_game& game, const net::sim_settings& conditions, const join_wish& wish, net::wire_hub* hub, int64_t now, stock::text& why ) {

	net::client_settings joining;

	if ( !of.play )
		of.play = &of.own;

	of.play->time = game.time;
	of.play->layers = game.layers;
	net::rules_join ( game.rules, joining );
	joining.simulate = hosted_simulated ( conditions );
	joining.conditions = conditions;
	joining.password = wish.password;
	joining.join = wish.asked;
	joining.link.code = wish.code;
	stock::bytes_copy ( joining.link.server_key, wish.key, PACKETS_KEY_BYTES );

	if ( !play::play_open ( *of.play, game.world.data ( ), game.world.count ( ), game.modules, true ) ) {

		why = of.play->problem;

		return false;

	}

	if ( game.authored ) {

		world::assets_share ( *game.authored, *of.play->in );
		world::patterns_share ( *game.authored, *of.play->in );

	}

	if ( !net::client_side_open ( of.session, *of.play->in, of.play->plan, joining, wish.server, hub, now, why ) ) {

		play::play_stop ( *of.play );

		return false;

	}

	of.session.jobs = of.play->crew;
	of.session.rerunning = &of.play->hearing.hushed;
	of.session.peers.drawn = game.time.smooth ? &of.play->smooth : nullptr;
	of.play->host.output.rewinder = &of.session;
	of.play->host.output.parts_seen = net::client_side_parts_given;
	of.play->host.output.seat_ask = net::client_side_seat_ask;
	of.play->host.output.mark = nullptr;
	of.play->host.output.probe_seen = net::client_side_probe;

	return true;

}

void match::joined_update ( joined& of, int64_t now, const input::device_frame* held, int64_t ahead ) {

	joined_hand hand;

	hand.play = of.play;
	hand.held = held;
	hand.ahead = ahead;
	hand.lost = held ? held->changes.lost : 0;

	int64_t before = of.play->ticks;

	net::client_side_update ( of.session, now, { &hand, joined_sample } );
	of.play->hearing.moment = play::hearing_moment::FRAME;
	play::telling_ran ( of.play->telling, *of.play->in );

	if ( of.play->ticks > before )
		play::hearing_tick ( of.play->hearing, *of.play->in, static_cast < double > ( of.play->ticks - before ) * of.session.step );

}

void match::joined_sample ( void* given, int64_t start, int64_t length, lathe::input& out ) {

	joined_hand& hand = *static_cast < joined_hand* > ( given );
	input::device_frame frame;

	if ( hand.held ) {

		frame = *hand.held;
		input::stamps_prune ( frame.changes, start + hand.ahead );
		input::stamps_window ( frame.changes, start + hand.ahead, length );
		frame.changes.lost = hand.lost;
		hand.lost = 0;

	}

	play::play_input ( *hand.play, &frame, out );
	hand.play->ticks++;
	play::hearing_begin ( hand.play->hearing, hand.play->ticks, play::hearing_moment::TICK );

}

bool match::joined_ahead ( joined& of, const input::device_frame& held, int64_t now ) {

	net::client_side& session = of.session;
	int64_t real = held.changes.window_start + held.changes.window_length;
	input::device_frame frame = held;
	lathe::input given;

	if ( session.peers.on || session.sampled_to == 0 || now <= session.sampled_to )
		return false;

	input::stamps_window ( frame.changes, session.sampled_to + real - now, now - session.sampled_to );

	if ( !play::answering_prepare ( *of.play, frame, given ) )
		return false;

	net::client_side_give ( session, net::client_side_owned ( session ), given );
	session.seen_time = session.view_time;
	play::answering_run ( *of.play );

	return true;

}

void match::joined_presses ( const joined& of, play::delay_watch& presses, int64_t until, int64_t began, int64_t ended ) {

	const net::link* server = net::endpoint_link ( of.session.link, 0 );
	int64_t since = until > presses.pressed ? static_cast < int64_t > ( static_cast < double > ( until - presses.pressed ) / 1.0e9 / net::client_side_interval ( of.session ) ) : 0;

	play::delays_tick ( presses, until, began, ended, of.session.tick - since );

	if ( server )
		play::delays_answer ( presses, of.session.snapshot_tick, net::rtt_value ( server->rtt ), ended );

}

double match::joined_part ( const joined& of, int64_t now ) {

	double step = net::client_side_interval ( of.session ) * 1.0e9;

	return step > 0.0 ? stock::clamp ( 1.0 + static_cast < double > ( now - of.session.next_at ) / step, 0.0, 1.0 ) : 1.0;

}

void match::joined_close ( joined& of, int64_t now ) {

	net::client_side_close ( of.session, now );
	of.session.jobs = nullptr;
	play::play_stop ( *of.play );
	of.play->host.output.rewinder = nullptr;
	of.play->host.output.parts_seen = nullptr;
	of.play->host.output.seat_ask = nullptr;
	of.play->host.output.probe_seen = nullptr;

}