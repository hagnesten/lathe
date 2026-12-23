#include "net/web/visits/visits.h"
#include "os/random/entropy/entropy.h"
#include "stock/codecs/hex/hex.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

net::visit_desk::~visit_desk ( ) {

	visits_close ( *this );

}

bool net::visits_open ( visit_desk& of, const os::net_address& at, const stock::text& page, stock::text& why ) {

	uint8_t key [ VISITS_KEY_BYTES ] = { };

	visits_close ( of );

	if ( !os::entropy_fill ( key, VISITS_KEY_BYTES ) ) {

		why = stock::text ( "the system gives no random numbers for a key" );

		return false;

	}

	os::socket_error begun = os::tcp_listen ( of.door, at );

	if ( begun != os::socket_error::NONE ) {

		why = stock::writer ( ).add ( "cannot listen on " ).add ( os::address_print ( at ) ).add ( ": " ).add ( os::socket_error_name ( begun ) ).take ( );

		return false;

	}

	of.key = stock::hex_write ( key, VISITS_KEY_BYTES );
	of.page = page;

	return true;

}

void net::visits_close ( visit_desk& of ) {

	for ( visit* one : of.visits ) {

		os::tcp_close ( one->link );
		stock::destroy ( one );

	}

	of.visits.clear ( );
	os::tcp_close ( of.door );

}

void net::visits_update ( visit_desk& of, int64_t now ) {

	os::tcp_socket link;
	os::net_address from;

	while ( os::tcp_accept ( of.door, link, from ) == os::socket_error::NONE ) {

		if ( of.visits.count ( ) == VISITS_MOST ) {

			os::tcp_close ( link );

			continue;

		}

		visit* made = stock::create < visit > ( stock::memory_tag::NET );

		made->link = link;
		made->since = now;
		made->talk.serving = true;
		made->talk.most = VISITS_MESSAGE_MOST;
		of.visits.push ( made );
		link = os::tcp_socket ( );

	}

	for ( int32_t i = of.visits.count ( ) - 1; i >= 0; i-- ) {

		visit* one = of.visits [ i ];

		if ( visits_turn ( of, *one, now ) )
			continue;

		os::tcp_close ( one->link );
		stock::destroy ( one );
		of.visits.remove ( i );

	}

}

bool net::visits_turn ( const visit_desk& of, visit& one, int64_t now ) {

	bool calling = one.step == visit_step::HEAD;

	visits_read ( of, one );
	visits_flush ( one );

	if ( calling && one.step == visit_step::KNOCKING )
		one.since = now;

	if ( one.link.state != os::tcp_state::OPEN || one.sending.count ( ) > VISITS_WAITING_MOST )
		return false;

	if ( one.step == visit_step::LEAVING && one.sending.empty ( ) )
		os::tcp_finish ( one.link );

	return one.step == visit_step::WELCOME || now - one.since < VISITS_PATIENCE;

}

void net::visits_read ( const visit_desk& of, visit& one ) {

	uint8_t bytes [ 4096 ];
	int32_t size = 0;
	os::socket_error state = os::socket_error::NONE;

	while ( state == os::socket_error::NONE && one.talk.messages.count ( ) < VISITS_MESSAGES_MOST ) {

		state = os::tcp_receive ( one.link, bytes, sizeof ( bytes ), size );

		if ( state != os::socket_error::NONE )
			break;

		if ( one.step == visit_step::HEAD ) {

			one.got.add ( bytes, size );
			visits_head ( of, one );

		} else if ( one.step != visit_step::LEAVING ) {

			chatter_feed ( one.talk, bytes, size );

		}

		if ( one.step == visit_step::KNOCKING && !one.talk.messages.empty ( ) )
			visits_knock ( of, one );

		one.sending.add ( one.talk.replies.data ( ), one.talk.replies.count ( ) );
		one.talk.replies.clear ( );

		if ( one.talk.ended )
			one.step = visit_step::LEAVING;

	}

	if ( state != os::socket_error::NONE && state != os::socket_error::EMPTY )
		os::tcp_close ( one.link );

}

void net::visits_head ( const visit_desk& of, visit& one ) {

	stock::text head ( reinterpret_cast < const char* > ( one.got.data ( ) ), one.got.count ( ) );
	int32_t end = head.find ( "\r\n\r\n" );

	if ( end < 0 ) {

		if ( one.got.count ( ) > VISITS_HEAD_MOST )
			visits_answer ( one, "431 Request Header Fields Too Large", "text/plain", stock::text ( "The request is too long." ) );

		return;

	}

	head = head.part ( 0, end + 2 );
	one.got.clear ( );

	stock::text key = visits_field ( head, "Sec-WebSocket-Key" );

	if ( head.starts ( "GET / HTTP/1.1\r\n" ) ) {

		visits_answer ( one, "200 OK", "text/html; charset=utf-8", of.page );

	} else if ( !head.starts ( "GET " VISITS_SOCKET_PATH " HTTP/1.1\r\n" ) ) {

		visits_answer ( one, "404 Not Found", "text/plain", stock::text ( "Nothing is here." ) );

	} else if ( key.empty ( ) || visits_field ( head, "Sec-WebSocket-Version" ) != "13" ) {

		visits_answer ( one, "400 Bad Request", "text/plain", stock::text ( "This address is for the page's own connection." ) );

	} else {

		stock::writer said;

		said.add ( "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " ).add ( chatter_answer ( key ) ).add ( "\r\n\r\n" );
		one.sending.add ( reinterpret_cast < const uint8_t* > ( said.get ( ) ), said.size ( ) );
		one.step = visit_step::KNOCKING;

	}

}

stock::text net::visits_field ( const stock::text& head, const char* name ) {

	int32_t size = stock::length ( name );
	int32_t at = head.find ( "\r\n" );

	while ( at >= 0 && at + 2 < head.size ( ) ) {

		int32_t from = at + 2;
		int32_t end = head.find ( "\r\n", from );

		if ( end > from + size && head [ from + size ] == ':' && stock::equal_folded ( head.part ( from, size ).get ( ), name ) ) {

			for ( from += size + 1; from < end && head [ from ] == ' '; from++ )
				;

			return head.part ( from, end - from );

		}

		at = end;

	}

	return stock::text ( );

}

void net::visits_answer ( visit& one, const char* status, const char* kind, const stock::text& body ) {

	stock::writer said;

	said.add ( "HTTP/1.1 " ).add ( status ).add ( "\r\nContent-Type: " ).add ( kind ).add ( "\r\nContent-Length: " ).number ( body.size ( ) );
	said.add ( "\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nContent-Security-Policy: default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'\r\nConnection: close\r\n\r\n" );
	said.add ( body );
	one.sending.add ( reinterpret_cast < const uint8_t* > ( said.get ( ) ), said.size ( ) );
	one.step = visit_step::LEAVING;

}

void net::visits_knock ( const visit_desk& of, visit& one ) {

	stock::text wanted = stock::writer ( ).add ( "open " ).add ( of.key ).take ( );
	const stock::list < uint8_t >& given = one.talk.messages [ 0 ].bytes;
	uint32_t differ = given.count ( ) == wanted.size ( ) ? 0 : 1;

	for ( int32_t i = 0; i < stock::min ( given.count ( ), wanted.size ( ) ); i++ )
		differ |= static_cast < uint32_t > ( given [ i ] ^ static_cast < uint8_t > ( wanted [ i ] ) );

	one.talk.messages.remove ( 0 );

	if ( differ == 0 )
		one.step = visit_step::WELCOME;
	else
		chatter_close ( one.talk, chatter_fault::PROTOCOL, "the key is wrong" );

}

void net::visits_say ( visit& one, chatter_kind kind, const uint8_t* bytes, int32_t size ) {

	chatter_frame ( kind, bytes, size, nullptr, one.sending );

}

void net::visits_words ( visit& one, const char* words ) {

	visits_say ( one, chatter_kind::WORDS, reinterpret_cast < const uint8_t* > ( words ), stock::length ( words ) );

}

void net::visits_flush ( visit& one ) {

	int32_t sent = 0;

	while ( one.sent < one.sending.count ( ) && os::tcp_send ( one.link, one.sending.data ( ) + one.sent, one.sending.count ( ) - one.sent, sent ) == os::socket_error::NONE )
		one.sent += sent;

	if ( one.sent < one.sending.count ( ) )
		return;

	one.sending.clear ( );
	one.sent = 0;

}