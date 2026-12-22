#include "net/web/errands/errands.h"
#include "stock/codecs/base64/base64.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"
#include "os/network/naming/naming.h"
#include "os/random/entropy/entropy.h"
#include "os/time/clock/clock.h"

net::errands::~errands ( ) {

	errands_drop ( *this );

}

void net::errands_drop ( errands& of ) {

	int64_t until = os::clock_now ( ) + ERRANDS_DROP_WAIT;

	while ( !of.all.empty ( ) )
		errands_end ( of, of.all.back ( )->number );

	for ( errand* one : of.ending ) {

		if ( !one->thread.started ( ) || !one->thread.join ( stock::max ( until - os::clock_now ( ), static_cast < int64_t > ( 0 ) ) ) )
			one->thread.forget ( );

		errand_release ( one );

	}

	of.ending.clear ( );

}

int32_t net::errands_ask ( errands& of, errand_wish& wish, const char* wrong ) {

	if ( of.all.count ( ) == ERRANDS_MOST )
		return 0;

	errand* made = stock::create < errand > ( stock::memory_tag::NET );

	made->wish = stock::move ( wish );
	made->number = of.next;
	made->holders.store ( 1 );
	of.next = of.next == 0x7FFFFFFF ? 1 : of.next + 1;
	made->refused = wrong != nullptr;
	of.all.push ( made );

	if ( wrong )
		errand_finish ( *made, errand_state::FAILED, wrong );
	else
		errands_tick ( of );

	return made->number;

}

net::errand* net::errands_find ( errands& of, int32_t number ) {

	for ( errand* one : of.all )
		if ( one->number == number )
			return one;

	return nullptr;

}

void net::errands_tick ( errands& of ) {

	int32_t busy = 0;

	for ( int32_t i = of.ending.count ( ) - 1; i >= 0; i-- ) {

		if ( of.ending [ i ]->holders.load ( ) > 1 )
			continue;

		of.ending [ i ]->thread.forget ( );
		errand_release ( of.ending [ i ] );
		of.ending.remove_fast ( i );

	}

	for ( errand* one : of.all )
		busy += one->holders.load ( ) > 1 ? 1 : 0;

	for ( errand* one : of.all ) {

		if ( busy >= ERRANDS_AT_ONCE )
			return;

		if ( one->refused || one->thread.started ( ) )
			continue;

		os::thread_settings how;

		how.name = "web";
		one->holders.add ( 1 );
		busy++;

		if ( one->thread.start ( errand_entry, one, how ) )
			continue;

		one->holders.add ( -1 );
		one->refused = true;
		errand_finish ( *one, errand_state::FAILED, "this computer has no room for another thread" );

	}

}

bool net::errands_say ( errands& of, int32_t number, bool words, const uint8_t* bytes, int32_t size ) {

	errand* to = errands_find ( of, number );

	if ( !to || size < 0 )
		return false;

	os::lock_hold hold ( to->guard );

	if ( to->state != errand_state::OPEN || to->saying_bytes + size > to->wish.most )
		return false;

	web_message& made = to->saying.emplace ( );

	made.words = words;
	made.bytes.add ( bytes, size );
	to->saying_bytes += size;

	return true;

}

const net::web_message* net::errands_hear ( errands& of, int32_t number ) {

	errand* from = errands_find ( of, number );

	if ( !from )
		return nullptr;

	os::lock_hold hold ( from->guard );

	if ( from->heard.empty ( ) )
		return nullptr;

	from->last = stock::move ( from->heard [ 0 ] );
	from->heard.remove ( 0 );
	from->heard_bytes -= from->last.bytes.count ( );
	from->last.bytes.push ( 0 );

	return &from->last;

}

void net::errands_end ( errands& of, int32_t number ) {

	for ( int32_t i = 0; i < of.all.count ( ); i++ ) {

		if ( of.all [ i ]->number != number )
			continue;

		of.all [ i ]->leaving.store ( true );
		of.ending.push ( of.all [ i ] );
		of.all.remove ( i );

		return;

	}

}
void net::errand_release ( errand* of ) {

	if ( of->holders.add ( -1 ) == 0 )
		stock::destroy ( of );

}

void net::errand_entry ( void* given ) {

	errand* of = static_cast < errand* > ( given );

	errand_run ( *of );
	errand_release ( of );

}

void net::errand_answer ( errand& of, const exchange& got, errand_state state ) {

	os::lock_hold hold ( of.guard );
	stock::writer lines;

	for ( const web_field& one : got.fields )
		lines.add ( one.name ).add ( ": " ).add ( one.value ).add ( "\n" );

	of.status = got.status;
	of.headers = lines.take ( );
	of.body = got.body;
	of.body.push ( 0 );
	of.state = state;

}

void net::errand_finish ( errand& of, errand_state state, const char* problem ) {

	os::lock_hold hold ( of.guard );

	of.state = state;
	of.problem = stock::text ( problem );

}

void net::errand_run ( errand& of ) {

	int64_t until = os::clock_now ( ) + of.wish.wait;
	exchange_wish asked = of.wish.asked;
	stock::text problem;
	place to;

	if ( !place_read ( of.wish.address, to ) )
		return errand_finish ( of, errand_state::FAILED, "the address is not one of http, https, ws or wss" );

	for ( int32_t onward = 0; onward <= ERRANDS_ONWARD_MOST; onward++ ) {

		errand_line line;
		exchange got;
		uint8_t random [ CHATTER_KEY_BYTES ] = { };

		os::entropy_fill ( random, CHATTER_KEY_BYTES );

		stock::text key = stock::base64_write ( random, CHATTER_KEY_BYTES );

		got.most = of.wish.most;
		got.bare = asked.method == "HEAD";

		if ( !errand_connect ( of, to, line, until ) || !errand_go ( of, to, asked, key, line, got, until ) ) {

			errand_finish ( of, errand_state::FAILED, line.problem.empty ( ) ? got.problem.get ( ) : line.problem.get ( ) );
			line_close ( line );

			return;

		}

		if ( to.socket ) {

			errand_talk ( of, line, got );
			line_close ( line );

			return;

		}

		line_close ( line );

		if ( errand_onward ( got, to, asked, problem ) )
			continue;

		if ( !problem.empty ( ) )
			return errand_finish ( of, errand_state::FAILED, problem.get ( ) );

		return errand_answer ( of, got, errand_state::DONE );

	}

	errand_finish ( of, errand_state::FAILED, "the server sends the request on without end" );

}

bool net::errand_connect ( errand& of, const place& to, errand_line& line, int64_t until ) {

	stock::list < os::net_address > found;

	if ( !os::naming_find ( to.host, found ) ) {

		line.problem = stock::writer ( ).add ( "no address is known for " ).add ( to.host ).take ( );

		return false;

	}

	for ( const os::net_address& one : found ) {

		int64_t deadline = stock::min ( until, os::clock_now ( ) + ERRANDS_CONNECT_WAIT );
		os::socket_error state = os::tcp_connect ( line.stream, os::address_moved ( one, to.port ) );

		if ( state == os::socket_error::NONE )
			state = os::tcp_connected ( line.stream );

		while ( state == os::socket_error::EMPTY && os::clock_now ( ) < deadline && !of.leaving.load ( ) ) {

			line_wait ( line, true, ERRANDS_TURN * 10 );
			state = os::tcp_connected ( line.stream );

		}

		if ( state == os::socket_error::NONE )
			break;

		os::tcp_close ( line.stream );

	}

	if ( line.stream.handle == 0 ) {

		line.problem = stock::writer ( ).add ( to.host ).add ( " does not answer" ).take ( );

		return false;

	}

	line.secured = to.secure;

	return !to.secure || secure_start ( line.secure, to.host, of.wish.pinned ? &of.wish.roots : nullptr, os::calendar_now ( ) );

}

bool net::errand_go ( errand& of, const place& to, const exchange_wish& asked, const stock::text& key, errand_line& line, exchange& into, int64_t until ) {

	stock::list < uint8_t > sent;

	exchange_write ( to, asked, key, sent );
	line_send ( line, sent.data ( ), sent.count ( ) );

	while ( into.step != exchange_step::DONE && into.step != exchange_step::FAILED ) {

		if ( of.leaving.load ( ) )
			return false;

		if ( os::clock_now ( ) > until )
			return exchange_fail ( into, "the server took longer than was allowed" );

		line_turn ( line, ERRANDS_TURN * 10 );
		secure_drop ( line.got, exchange_feed ( into, line.got.data ( ), line.got.count ( ) ) );

		if ( line.ended )
			exchange_end ( into, line.goodbye );

	}

	if ( into.step == exchange_step::FAILED || !to.socket )
		return into.step == exchange_step::DONE;

	const stock::text* answer = exchange_field ( into, "Sec-WebSocket-Accept" );
	const stock::text* upgrade = exchange_field ( into, "Upgrade" );

	if ( into.status == 101 && answer && *answer == chatter_answer ( key ) && upgrade && stock::equal_folded ( upgrade->get ( ), "websocket" ) )
		return true;

	into.problem = stock::writer ( ).add ( "the server does not talk over sockets there, it answered " ).number ( into.status ).take ( );

	return false;

}

bool net::errand_onward ( const exchange& got, place& to, exchange_wish& asked, stock::text& problem ) {

	const char* private_ones [ 3 ] = { "Authorization", "Cookie", "Proxy-Authorization" };
	const stock::text* where = exchange_field ( got, "Location" );
	bool keeps = got.status == 307 || got.status == 308;
	place next;

	if ( !where || ( !keeps && got.status != 301 && got.status != 302 && got.status != 303 ) )
		return false;

	if ( !place_onward ( to, *where, next ) || next.socket || ( to.secure && !next.secure ) ) {

		problem = stock::text ( "the server sends the request on to where it may not go" );

		return false;

	}

	if ( !keeps && asked.method != "HEAD" && ( got.status == 303 || asked.method == "POST" ) ) {

		asked.method = stock::text ( "GET" );
		asked.body.clear ( );

		for ( int32_t i = asked.fields.count ( ) - 1; i >= 0; i-- )
			if ( stock::equal_folded ( asked.fields [ i ].name.get ( ), "Content-Type" ) )
				asked.fields.remove ( i );

	}

	for ( int32_t i = asked.fields.count ( ) - 1; i >= 0 && !place_same_door ( to, next ); i-- )
		for ( const char* one : private_ones )
			if ( stock::equal_folded ( asked.fields [ i ].name.get ( ), one ) ) {

				asked.fields.remove ( i );

				break;

			}

	to = next;

	return true;

}

void net::errand_talk ( errand& of, errand_line& line, const exchange& got ) {

	chatter with;
	int64_t heard_at = os::clock_now ( );
	int64_t asked_at = heard_at;

	with.most = of.wish.most;
	errand_answer ( of, got, errand_state::OPEN );

	while ( !with.ended && !line.ended && !of.leaving.load ( ) ) {

		stock::list < web_message > saying;
		int64_t now = os::clock_now ( );

		if ( !line.got.empty ( ) ) {

			chatter_feed ( with, line.got.data ( ), line.got.count ( ) );
			line.got.clear ( );
			heard_at = now;
			asked_at = now;

		}

		if ( now - asked_at > ERRANDS_QUIET ) {

			chatter_say ( chatter_kind::PING, nullptr, 0, with.replies );
			asked_at = now;

		}

		if ( now - heard_at > 2 * ERRANDS_QUIET + ERRANDS_QUIET / 2 )
			line_lose ( line, "the server has gone quiet" );

		{

			os::lock_hold hold ( of.guard );

			if ( line.sending.empty ( ) ) {

				saying = stock::move ( of.saying );
				of.saying = stock::list < web_message > ( );
				of.saying_bytes = 0;

			}

			for ( web_message& one : with.messages ) {

				of.heard_bytes += one.bytes.count ( );
				of.heard.push ( stock::move ( one ) );

			}

			with.messages.clear ( );

			if ( of.heard_bytes > of.wish.most || of.heard.count ( ) > ERRANDS_HEARD_MOST )
				chatter_close ( with, chatter_fault::TOO_LARGE, "the game did not take what the server sent in time" );

		}

		for ( const web_message& one : saying )
			chatter_say ( one.words ? chatter_kind::WORDS : chatter_kind::BYTES, one.bytes.data ( ), one.bytes.count ( ), with.replies );

		line_send ( line, with.replies.data ( ), with.replies.count ( ) );
		with.replies.clear ( );
		line_turn ( line, ERRANDS_TURN );

	}

	if ( of.leaving.load ( ) && !with.ended ) {

		chatter_close ( with, chatter_fault::NORMAL, "" );
		line_send ( line, with.replies.data ( ), with.replies.count ( ) );

	}

	if ( with.ended )
		return errand_finish ( of, with.problem.empty ( ) ? errand_state::DONE : errand_state::FAILED, with.problem.get ( ) );

	errand_finish ( of, errand_state::FAILED, line.problem.empty ( ) ? "the connection was lost" : line.problem.get ( ) );

}

void net::line_send ( errand_line& of, const uint8_t* bytes, int32_t size ) {

	of.waiting.add ( bytes, size );

	if ( !of.secured )
		of.sending.add ( of.waiting.data ( ), of.waiting.count ( ) );
	else if ( !secure_send ( of.secure, of.waiting.data ( ), of.waiting.count ( ) ) )
		return;

	of.waiting.clear ( );

}

void net::line_turn ( errand_line& of, int64_t wait ) {

	uint8_t bytes [ ERRANDS_STEP ];

	for ( ;; ) {

		int32_t sent = 0;

		if ( of.secured ) {

			of.sending.add ( of.secure.outgoing.data ( ), of.secure.outgoing.count ( ) );
			of.secure.outgoing.clear ( );

		}

		if ( of.sending.empty ( ) || os::tcp_send ( of.stream, of.sending.data ( ), of.sending.count ( ), sent ) != os::socket_error::NONE || sent == 0 )
			break;

		secure_drop ( of.sending, sent );

	}

	line_wait ( of, !of.sending.empty ( ), wait );

	for ( int32_t turns = 0; turns < 16 && !of.ended; turns++ ) {

		int32_t size = 0;
		os::socket_error state = os::tcp_receive ( of.stream, bytes, ERRANDS_STEP, size );

		if ( state == os::socket_error::EMPTY )
			break;

		if ( state != os::socket_error::NONE ) {

			of.ended = true;
			of.goodbye = !of.secured && state == os::socket_error::ENDED;

			break;

		}

		if ( !of.secured ) {

			of.got.add ( bytes, size );

			continue;

		}

		secure_feed ( of.secure, bytes, size );
		of.got.add ( of.secure.plain.data ( ), of.secure.plain.count ( ) );
		of.secure.plain.clear ( );

		if ( of.secure.state == secure_state::FAILED )
			line_lose ( of, of.secure.problem.get ( ) );

		of.goodbye = of.secure.state == secure_state::ENDED;
		of.ended = of.ended || of.goodbye;

	}

	if ( of.secured && !of.waiting.empty ( ) )
		line_send ( of, nullptr, 0 );

}

void net::line_wait ( const errand_line& of, bool to_send, int64_t wait ) {

	os::socket_watch one = os::tcp_watch ( of.stream, !to_send, to_send );

	os::sockets_wait ( &one, 1, wait );

}

void net::line_lose ( errand_line& of, const char* why ) {

	of.ended = true;
	of.problem = stock::text ( why );

}

void net::line_close ( errand_line& of ) {

	int64_t until = os::clock_now ( ) + ERRANDS_GOODBYE;

	if ( of.secured )
		secure_end ( of.secure );

	do {

		line_turn ( of, 0 );

		if ( !of.sending.empty ( ) )
			line_wait ( of, true, ERRANDS_TURN );

	} while ( !of.sending.empty ( ) && !of.ended && os::clock_now ( ) < until );

	os::tcp_close ( of.stream );

}