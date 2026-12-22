#include "tests/web_tests/web_tests.h"
#include "stock/codecs/base64/base64.h"
#include "stock/codecs/hex/hex.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"
#include "os/network/naming/naming.h"
#include "os/time/clock/clock.h"
#include "play/session/session.h"

tests::web_server::~web_server ( ) {

	os::tcp_close ( stream );
	os::tcp_close ( listener );

}

bool tests::web_server_open ( web_server& of ) {

	return os::tcp_listen ( of.listener, os::address_loopback ( os::address_family::V4, 0 ) ) == os::socket_error::NONE && os::tcp_local ( of.listener, of.at ) == os::socket_error::NONE;

}

void tests::web_server_say ( web_server& of, const void* bytes, int32_t size ) {

	const uint8_t* from = static_cast < const uint8_t* > ( bytes );

	if ( of.secret )
		of.secret->outward.close ( net::record_kind::DATA, from, size, of.secret->outgoing );
	else
		of.sending.add ( from, size );

}

void tests::web_server_turn ( web_server& of ) {

	uint8_t bytes [ 4096 ];
	os::net_address from;
	int32_t size = 0;

	if ( of.stream.handle == 0 ) {

		of.got.clear ( );
		of.closing = false;
		of.talking = false;

		if ( os::tcp_accept ( of.listener, of.stream, from ) != os::socket_error::NONE )
			return;

	}

	os::socket_error state = os::tcp_receive ( of.stream, bytes, sizeof ( bytes ), size );

	if ( state != os::socket_error::NONE && state != os::socket_error::EMPTY )
		return os::tcp_close ( of.stream );

	if ( of.secret ) {

		of.secret->feed ( bytes, size );
		of.got.add ( of.secret->plain.data ( ), of.secret->plain.count ( ) );
		of.secret->plain.clear ( );

	} else {

		of.got.add ( bytes, size );

	}

	stock::text said ( reinterpret_cast < const char* > ( of.got.data ( ) ), of.got.count ( ) );
	int32_t end = of.talking ? -1 : said.find ( "\r\n\r\n" );

	if ( of.talking )
		web_server_frames ( of );

	if ( end >= 0 && !of.closing ) {

		of.asked.push ( said );
		of.got.clear ( );
		web_server_answer ( of, said );

	}

	if ( of.secret ) {

		of.sending.add ( of.secret->outgoing.data ( ), of.secret->outgoing.count ( ) );
		of.secret->outgoing.clear ( );

	}

	if ( !of.sending.empty ( ) && os::tcp_send ( of.stream, of.sending.data ( ), of.sending.count ( ), size ) == os::socket_error::NONE )
		net::secure_drop ( of.sending, size );

	if ( of.closing && of.sending.empty ( ) )
		os::tcp_close ( of.stream );

}

void tests::web_server_answer ( web_server& of, const stock::text& head ) {

	int32_t from = head.find ( " " ) + 1;
	stock::text path = head.part ( from, head.find ( " ", from ) - from );
	stock::writer out;

	of.closing = true;

	if ( path == "/counted" )
		out.add ( "HTTP/1.1 200 OK\r\nContent-Length: 5\r\nX-Kind: counted\r\n\r\nhello" );
	else if ( path == "/cut" )
		out.add ( "HTTP/1.1 200 OK\r\ntransfer-encoding: chunked\r\n\r\n3\r\nhel\r\n2;x=1\r\nlo\r\n0\r\n\r\n" );
	else if ( path == "/short" )
		out.add ( "HTTP/1.1 200 OK\r\nContent-Length: 50\r\n\r\nhello" );
	else if ( path == "/moved" )
		out.add ( "HTTP/1.1 302 Found\r\nLocation: counted\r\nContent-Length: 0\r\n\r\n" );
	else if ( path == "/round" )
		out.add ( "HTTP/1.1 302 Found\r\nLocation: /round\r\nContent-Length: 0\r\n\r\n" );
	else if ( path == "/away" )
		out.add ( "HTTP/1.1 307 Temporary Redirect\r\nLocation: " ).add ( of.other ).add ( "\r\nContent-Length: 0\r\n\r\n" );
	else if ( path == "/quiet" )
		of.closing = false;
	else if ( path == "/socket" ) {

		int32_t key = head.find ( "Sec-WebSocket-Key: " ) + 19;

		of.closing = false;
		of.talking = true;
		out.add ( "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " ).add ( net::chatter_answer ( head.part ( key, head.find ( "\r\n", key ) - key ) ) ).add ( "\r\n\r\n" );

	} else
		out.add ( "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n" );

	web_server_say ( of, out.get ( ), out.size ( ) );

	if ( of.secret && of.closing )
		of.secret->outward.close ( net::record_kind::ALERT, reinterpret_cast < const uint8_t* > ( "\1\0" ), 2, of.secret->outgoing );

}

void tests::web_server_frames ( web_server& of ) {

	while ( of.got.count ( ) >= 6 ) {

		uint8_t* at = of.got.data ( );
		int32_t size = at [ 1 ] & 0x7F;
		uint8_t kind = at [ 0 ] & 0x0F;

		if ( of.got.count ( ) < 6 + size )
			return;

		for ( int32_t i = 0; i < size; i++ )
			at [ 6 + i ] ^= at [ 2 + ( i & 3 ) ];

		of.pongs += kind == 10 ? 1 : 0;

		if ( kind == 1 || kind == 2 ) {

			const uint8_t first [ 2 ] = { kind, 1 };
			const uint8_t rest [ 5 ] = { 0x89, 1, 'p', 0x80, static_cast < uint8_t > ( size - 1 ) };

			web_server_say ( of, first, 2 );
			web_server_say ( of, at + 6, 1 );
			web_server_say ( of, rest, 5 );
			web_server_say ( of, at + 7, size - 1 );

		}

		if ( kind == 8 ) {

			const uint8_t bye [ 4 ] = { 0x88, 2, 3, 0xE8 };

			web_server_say ( of, bye, 4 );
			of.closing = true;

		}

		net::secure_drop ( of.got, 6 + size );

	}

}

stock::text tests::web_address ( const web_server& of, const char* path ) {

	return stock::writer ( ).add ( of.secret ? "https://127.0.0.1:" : "http://127.0.0.1:" ).number ( of.at.port ).add ( path ).take ( );

}

const net::errand& tests::web_wait ( net::errands& of, int32_t number, web_server& server, web_server* second ) {

	int64_t until = os::clock_now ( ) + WEB_TEST_WAIT;

	for ( ;; ) {

		net::errand& one = *net::errands_find ( of, number );

		web_server_turn ( server );

		if ( second )
			web_server_turn ( *second );

		{

			os::lock_hold hold ( one.guard );

			if ( one.state != net::errand_state::WAITING || os::clock_now ( ) > until )
				return one;

		}

		os::clock_rest ( 1000000 );

	}

}

int32_t tests::web_get ( net::errands& of, const stock::text& address ) {

	net::errand_wish wish;

	wish.address = address;

	return net::errands_ask ( of, wish, nullptr );

}

bool tests::web_told ( const net::errand& of, const char* body ) {

	return of.state == net::errand_state::DONE && of.status == 200 && stock::equal ( reinterpret_cast < const char* > ( of.body.data ( ) ), body );

}

void tests::web_addresses_are_read_and_followed ( check& report ) {

	const char* bad [ 14 ] = { "", "game.test", "ftp://game.test/", "http://", "http:///x", "http://me@game.test/", "http://game.test:0/", "http://game.test:70000/", "http://game .test/", "http://game.test/a b", "http://game.test/\r\nX: 1", "http://[::1/", "http://[::1]x/", "http://game..test/" };
	net::place at;
	net::place next;
	int32_t taken = 0;

	report.expect ( net::place_read ( stock::text ( "HTTPS://Game.test/a/b?c=1#d" ), at ) && at.secure && !at.socket && at.port == 443 && at.host == "Game.test" && at.path == "/a/b?c=1", "an address falls into its parts, without the mark" );
	report.expect ( net::place_onward ( at, stock::text ( "e" ), next ) && next.path == "/a/e" && next.host == "Game.test" && next.secure, "a neighbor" );
	report.expect ( net::place_onward ( at, stock::text ( "/e" ), next ) && next.path == "/e" && net::place_onward ( at, stock::text ( "?f" ), next ) && next.path == "/a/b?f", "a path from the top, another question" );
	report.expect ( net::place_onward ( at, stock::text ( "//other.test:81/" ), next ) && next.secure && next.port == 81 && next.host == "other.test" && !net::place_same_door ( at, next ), "another server" );
	report.expect ( net::place_read ( stock::text ( "ws://[::1]:8080" ), at ) && at.socket && !at.secure && at.host == "::1" && at.port == 8080 && at.path == "/" && net::place_called ( at ) == "[::1]:8080", "an address of numbers" );

	for ( const char* one : bad )
		taken += net::place_read ( stock::text ( one ), at ) ? 1 : 0;

	report.same ( taken, 0, "and what is no address is refused" );

}

void tests::web_answers_come_whole_however_they_are_cut ( check& report ) {

	const char* whole = "HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 200 OK\r\nX-One:  two \r\nTransfer-Encoding: chunked\r\n\r\n4\r\nWiki\r\n6;a=b\r\npedia \r\nE\r\nin \r\n\r\nchunks.\r\n0\r\nExtra: 1\r\n\r\n";
	int32_t size = stock::length ( whole );
	int32_t wrong = 0;

	for ( int32_t step = 1; step < 40; step++ ) {

		net::exchange got;

		got.most = 1000;

		for ( int32_t at = 0; at < size; at += step )
			net::exchange_feed ( got, reinterpret_cast < const uint8_t* > ( whole + at ), step < size - at ? step : size - at );

		const stock::text* field = net::exchange_field ( got, "x-one" );
		stock::text body ( reinterpret_cast < const char* > ( got.body.data ( ) ), got.body.count ( ) );

		wrong += got.step == net::exchange_step::DONE && got.status == 200 && body == "Wikipedia in \r\n\r\nchunks." && field && *field == "two" ? 0 : 1;

	}

	report.same ( wrong, 0, "an answer in pieces is the same however the network cuts it" );

}

void tests::packed_web_answers_are_unpacked ( check& report ) {

	const char* packed = "1f8b0800000000000400cbcf4b55282ec9cf4bd5512829cf87308b7514f247b230005b22bcff14010000";
	const char* heads [ 3 ] = { "HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nContent-Length: 42\r\n\r\n", "HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nTransfer-Encoding: chunked\r\n\r\n2a\r\n", "HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\n\r\n" };
	const char* tails [ 3 ] = { "", "\r\n0\r\n\r\n", "" };
	stock::random_state random = stock::random_seeded ( 7 );
	stock::list < uint8_t > body;
	int32_t wrong = 0;

	stock::hex_read ( packed, stock::length ( packed ), body );

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::list < uint8_t > bytes;
		net::exchange got;
		net::exchange small;

		bytes.add ( reinterpret_cast < const uint8_t* > ( heads [ i ] ), stock::length ( heads [ i ] ) );
		bytes.add ( body.data ( ), body.count ( ) );
		bytes.add ( reinterpret_cast < const uint8_t* > ( tails [ i ] ), stock::length ( tails [ i ] ) );
		got.most = 276;
		small.most = 275;

		for ( uint8_t one : bytes )
			net::exchange_feed ( got, &one, 1 );

		net::exchange_end ( got, true );
		net::exchange_feed ( small, bytes.data ( ), bytes.count ( ) );
		net::exchange_end ( small, true );

		bool same = got.step == net::exchange_step::DONE && got.body.count ( ) == 276;

		for ( int32_t at = 0; same && at < 276; at++ )
			same = got.body [ at ] == static_cast < uint8_t > ( "one stone, two stones, " [ at % 23 ] );

		wrong += same ? 0 : 1;
		wrong += small.step == net::exchange_step::FAILED && small.problem == "the answer is larger than was allowed" ? 0 : 1;

	}

	report.same ( wrong, 0, "an answer another program packed comes out whole, with a length, in pieces or open, and never larger than was allowed" );

	for ( int32_t i = 0; i < 5000; i++ ) {

		stock::list < uint8_t > bytes = body;
		net::exchange got;

		bytes [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] ^= static_cast < uint8_t > ( 1 + stock::random_below ( random, 255 ) );
		got.most = 1000;
		net::exchange_feed ( got, reinterpret_cast < const uint8_t* > ( heads [ 2 ] ), stock::length ( heads [ 2 ] ) );
		net::exchange_feed ( got, bytes.data ( ), bytes.count ( ) - static_cast < int32_t > ( stock::random_below ( random, 3 ) ) );
		net::exchange_end ( got, true );
		wrong += got.step == net::exchange_step::FAILED || ( got.step == net::exchange_step::DONE && got.body.count ( ) == 276 ) ? 0 : 1;

	}

	report.same ( wrong, 0, "damage in it ends in the whole answer or a reason" );

	net::exchange other;
	const char* strange = "HTTP/1.1 200 OK\r\nContent-Encoding: br\r\nContent-Length: 1\r\n\r\nx";

	other.most = 10;
	net::exchange_feed ( other, reinterpret_cast < const uint8_t* > ( strange ), stock::length ( strange ) );
	report.expect ( other.step == net::exchange_step::FAILED, "one packed in a way that was not asked for is refused" );

	net::place to;
	net::exchange_wish wish;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > ranged;

	net::exchange_write ( to, wish, stock::text ( ), plain );
	wish.fields.push ( { stock::text ( "range" ), stock::text ( "bytes=0-9" ) } );
	net::exchange_write ( to, wish, stock::text ( ), ranged );
	report.expect ( stock::text ( reinterpret_cast < const char* > ( plain.data ( ) ), plain.count ( ) ).find ( "Accept-Encoding: gzip\r\n" ) > 0 && stock::text ( reinterpret_cast < const char* > ( ranged.data ( ) ), ranged.count ( ) ).find ( "Accept-Encoding: identity\r\n" ) > 0, "a part of a file is asked for as it is, since half a packed file cannot be read" );

}

void tests::damaged_web_answers_are_refused ( check& report ) {

	const char* bad [ 9 ] = { "SSH-2.0-x\r\n", "HTTP/1.1 20 OK\r\n", "HTTP/1.1 200 OK\r\nContent-Length: 5\r\nContent-Length: 6\r\n\r\n", "HTTP/1.1 200 OK\r\nContent-Length: 5\r\nTransfer-Encoding: chunked\r\n\r\n", "HTTP/1.1 200 OK\r\nContent-Length: -5\r\n\r\n", "HTTP/1.1 200 OK\r\nContent-Length: 1001\r\n\r\n", "HTTP/1.1 200 OK\r\nTransfer-Encoding: gzip\r\n\r\n", "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nxyz\r\n", "HTTP/1.1 200 OK\r\nbad name: 1\r\n\r\n" };
	const char* good = "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\nX: y\r\n\r\n5\r\nhello\r\n0\r\n\r\n";
	stock::random_state random = stock::random_seeded ( 5 );
	stock::list < net::web_field > fields;
	int32_t wrong = 0;

	for ( const char* one : bad ) {

		net::exchange got;

		got.most = 1000;
		net::exchange_feed ( got, reinterpret_cast < const uint8_t* > ( one ), stock::length ( one ) );
		wrong += got.step == net::exchange_step::FAILED && !got.problem.empty ( ) ? 0 : 1;

	}

	report.same ( wrong, 0, "answers that contradict themselves are refused, each with its reason" );

	for ( int32_t i = 0; i < 20000; i++ ) {

		stock::list < uint8_t > bytes;
		net::exchange got;

		bytes.add ( reinterpret_cast < const uint8_t* > ( good ), stock::length ( good ) );
		bytes [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );
		got.most = 100;
		net::exchange_feed ( got, bytes.data ( ), bytes.count ( ) );
		net::exchange_end ( got, true );
		wrong += got.body.count ( ) > 100 || ( got.step != net::exchange_step::DONE && got.step != net::exchange_step::FAILED ) ? 1 : 0;

	}

	report.same ( wrong, 0, "damage never takes more than was allowed, and always ends" );
	report.expect ( !net::exchange_fields ( "X-One: 1\nX-Two: a:b", fields ) && fields.count ( ) == 2 && fields [ 1 ].value == "a:b", "a game's headers are read" );
	report.expect ( net::exchange_fields ( "X-One: 1\rHost: evil", fields ) && net::exchange_fields ( "Content-Length: 5", fields ) && net::exchange_fields ( "X One: 1", fields ), "and may not forge another line or one of the engine's" );

}

void tests::socket_frames_match_rfc_6455 ( check& report ) {

	const uint8_t mask [ 4 ] = { 0x37, 0xFA, 0x21, 0x3D };
	stock::list < uint8_t > out;
	net::chatter with;

	report.same ( net::chatter_answer ( stock::text ( "dGhlIHNhbXBsZSBub25jZQ==" ) ), "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=", "the answer to the key of section 1.3" );
	net::chatter_frame ( net::chatter_kind::WORDS, reinterpret_cast < const uint8_t* > ( "Hello" ), 5, mask, out );
	report.same ( stock::hex_write ( out.data ( ), out.count ( ) ), "818537fa213d7f9f4d5158", "the masked message of section 5.7" );
	with.most = 100000;
	out.clear ( );
	stock::hex_read ( "010348656c890548656c6c6f80026c6f", 32, out );

	for ( uint8_t one : out )
		net::chatter_feed ( with, &one, 1 );

	report.expect ( with.messages.count ( ) == 1 && with.messages [ 0 ].words && with.messages [ 0 ].bytes.count ( ) == 5 && stock::bytes_equal ( with.messages [ 0 ].bytes.data ( ), "Hello", 5 ), "one in two parts, with a question between, byte by byte" );
	report.expect ( with.replies.count ( ) == 11 && with.replies [ 0 ] == 0x8A, "the question is answered" );
	out.clear ( );
	stock::hex_read ( "827e0100", 8, out );
	out.resize ( 4 + 256 );
	net::chatter_feed ( with, out.data ( ), out.count ( ) );
	out.clear ( );
	stock::hex_read ( "827f0000000000010000", 20, out );
	out.resize ( 10 + 65536 );
	net::chatter_feed ( with, out.data ( ), out.count ( ) );
	report.expect ( with.messages.count ( ) == 3 && with.messages [ 1 ].bytes.count ( ) == 256 && with.messages [ 2 ].bytes.count ( ) == 65536 && !with.ended, "both longer lengths" );

}

void tests::damaged_socket_frames_end_the_connection ( check& report ) {

	const char* bad [ 9 ] = { "8185000000004141414141", "c10141", "830141", "8001", "0901", "897e0080", "8101ff", "827fffffffffffffffff", "880103" };
	stock::random_state random = stock::random_seeded ( 6 );
	int32_t wrong = 0;

	for ( const char* one : bad ) {

		stock::list < uint8_t > bytes;
		net::chatter with;

		with.most = 1000;
		stock::hex_read ( one, stock::length ( one ), bytes );
		bytes.push ( 0 );
		net::chatter_feed ( with, bytes.data ( ), bytes.count ( ) );
		wrong += with.ended && !with.problem.empty ( ) && with.replies.count ( ) == 8 && with.messages.empty ( ) ? 0 : 1;

	}

	report.same ( wrong, 0, "a mask from the server, marks nobody agreed on, orphans, questions in parts or too long, bad letters, huge sizes and half a reason each end it with a goodbye" );

	for ( int32_t i = 0; i < 5000; i++ ) {

		uint8_t bytes [ 64 ];
		net::chatter with;

		with.most = 100;

		for ( uint8_t& one : bytes )
			one = static_cast < uint8_t > ( stock::random_below ( random, stock::random_below ( random, 2 ) == 0 ? 256 : 4 ) );

		bytes [ 0 ] = static_cast < uint8_t > ( 0x80 | stock::random_below ( random, 11 ) );
		net::chatter_feed ( with, bytes, sizeof ( bytes ) );

		for ( const net::web_message& one : with.messages )
			wrong += one.bytes.count ( ) > 100 ? 1 : 0;

	}

	report.same ( wrong, 0, "and noise gives no message larger than was allowed" );

}

void tests::names_are_looked_up_from_replies_and_files ( check& report ) {

	const char* reply = "1234818000010002000000000377777703676d6504746573740000010001c00c000500010000003c00070465646765c010c02a000100010000003c0004c0000207";
	const char* hosts = "# a comment\n127.0.0.1 localhost\n10.0.0.7\tgame.test  alias.test # no.test\r\n::9 Game.Test";
	const char* servers = "search home\nnameserver 192.0.2.1\n nameserver 2001:db8::1 \nnameserver nonsense\n";
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > asked;
	stock::list < os::net_address > found;
	stock::list < stock::text > whole;
	stock::random_state random = stock::random_seeded ( 4 );
	stock::text name ( "www.gme.test" );
	int32_t taken = 0;

	os::naming_ask ( name, 0x1234, NAMING_KIND_V4, asked );
	report.same ( stock::hex_write ( asked.data ( ), asked.count ( ) ), "1234010000010000000000000377777703676d6504746573740000010001", "a question asks for one name and kind" );
	stock::hex_read ( reply, stock::length ( reply ), bytes );
	report.expect ( os::naming_read ( bytes.data ( ), bytes.count ( ), name, 0x1234, NAMING_KIND_V4, found ) && found.count ( ) == 1 && os::address_print ( os::address_moved ( found [ 0 ], 80 ) ) == "192.0.2.7:80", "a reply by way of another name gives the address" );
	report.expect ( !os::naming_read ( bytes.data ( ), bytes.count ( ), name, 0x1235, NAMING_KIND_V4, found ) && !os::naming_read ( bytes.data ( ), bytes.count ( ), stock::text ( "www.gmf.test" ), 0x1234, NAMING_KIND_V4, found ) && !os::naming_read ( bytes.data ( ), bytes.count ( ), name, 0x1234, NAMING_KIND_V6, found ), "one to another question does not" );

	asked [ 2 ] = 0x81;
	asked [ 3 ] = 0x83;
	found.clear ( );
	report.expect ( os::naming_read ( asked.data ( ), asked.count ( ), name, 0x1234, NAMING_KIND_V4, found ) && found.empty ( ), "a reply that nobody has the name ends the wait for one" );

	for ( int32_t i = 0; i < 20000; i++ ) {

		stock::list < uint8_t > bad = bytes;

		found.clear ( );

		for ( int32_t n = 0; n < 3; n++ )
			bad [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bad.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );

		os::naming_read ( bad.data ( ), static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bad.count ( ) + 1 ) ) ), name, 0x1234, NAMING_KIND_V4, found );
		taken += found.count ( ) > 2 ? 1 : 0;

	}

	report.same ( taken, 0, "damaged replies are read within their bounds" );
	found.clear ( );
	os::naming_hosts ( hosts, stock::length ( hosts ), stock::text ( "game.test" ), found );
	report.expect ( found.count ( ) == 2 && found [ 0 ].bytes [ 0 ] == 10 && found [ 1 ].family == os::address_family::V6, "a file of hosts gives both addresses" );
	os::naming_hosts ( hosts, stock::length ( hosts ), stock::text ( "no.test" ), found );
	report.same ( found.count ( ), 2, "and nothing from a comment" );
	found.clear ( );
	os::naming_servers ( servers, stock::length ( servers ), found );
	report.expect ( found.count ( ) == 2 && found [ 0 ].port == 53 && found [ 1 ].family == os::address_family::V6, "two name servers are known" );
	found.clear ( );
	os::naming_endings ( servers, stock::length ( servers ), stock::text ( "game" ), whole );
	os::naming_endings ( servers, stock::length ( servers ), stock::text ( "game.test" ), whole );
	report.expect ( whole.count ( ) == 3 && whole [ 0 ] == "game.home" && whole [ 1 ] == "game" && whole [ 2 ] == "game.test", "a short name is looked for in the network's own endings first" );
	report.expect ( os::naming_find ( stock::text ( "localhost" ), found ) && os::address_is_loopback ( found [ 0 ] ), "localhost is this computer without asking anybody" );

}

void tests::web_requests_are_answered_and_sent_on ( check& report ) {

	web_server server;
	web_server second;
	net::errands errands;

	if ( !report.expect ( web_server_open ( server ) && web_server_open ( second ), "two servers listen on this computer" ) )
		return;

	const net::errand& counted = web_wait ( errands, web_get ( errands, web_address ( server, "/counted" ) ), server );

	report.expect ( web_told ( counted, "hello" ) && counted.headers == "Content-Length: 5\nX-Kind: counted\n", counted.problem.empty ( ) ? "an answer with a length" : counted.problem.get ( ) );
	report.expect ( web_told ( web_wait ( errands, web_get ( errands, web_address ( server, "/cut" ) ), server ), "hello" ), "one in pieces" );
	report.expect ( web_told ( web_wait ( errands, web_get ( errands, web_address ( server, "/moved" ) ), server ), "hello" ), "one that has moved" );
	report.same ( web_wait ( errands, web_get ( errands, web_address ( server, "/nothing" ) ), server ).status, 404, "a refusal is an answer too" );
	report.same ( web_wait ( errands, web_get ( errands, web_address ( server, "/short" ) ), server ).problem, "the connection ended before the whole answer had come", "half an answer is none" );
	report.same ( web_wait ( errands, web_get ( errands, web_address ( server, "/round" ) ), server ).problem, "the server sends the request on without end", "nor is a circle" );
	report.same ( web_wait ( errands, web_get ( errands, stock::text ( "file:///etc/hosts" ) ), server ).problem, "the address is not one of http, https, ws or wss", "files are not the web" );

	net::errand_wish wish;

	server.other = web_address ( second, "/counted" );
	wish.address = web_address ( server, "/away" );
	wish.asked.method = stock::text ( "POST" );
	wish.asked.body.add ( reinterpret_cast < const uint8_t* > ( "score=5" ), 7 );
	net::exchange_fields ( "Authorization: secret\nX-Game: Kite", wish.asked.fields );
	report.expect ( web_told ( web_wait ( errands, net::errands_ask ( errands, wish, nullptr ), server, &second ), "hello" ), "a request sent on to another server is answered there" );

	const stock::text& first = server.asked.back ( );
	const stock::text& last = second.asked.back ( );

	report.expect ( first.find ( "Authorization: secret\r\n" ) > 0 && first.find ( "Content-Length: 7\r\n" ) > 0 && first.ends ( "\r\n\r\nscore=5" ), "the first had the secret and the body" );
	report.expect ( last.starts ( "POST /counted HTTP/1.1\r\n" ) && last.find ( "Authorization" ) < 0 && last.find ( "X-Game: Kite\r\n" ) > 0 && last.ends ( "\r\n\r\nscore=5" ), "the second gets the body, not the secret" );

	net::errand_wish hurried;

	hurried.address = web_address ( server, "/quiet" );
	hurried.wait = 200000000;
	report.same ( web_wait ( errands, net::errands_ask ( errands, hurried, nullptr ), server ).problem, "the server took longer than was allowed", "nobody waits longer than was asked" );
	os::tcp_close ( second.listener );
	report.expect ( web_wait ( errands, web_get ( errands, web_address ( second, "/counted" ) ), server ).problem.ends ( "does not answer" ), "and a server that is not there is named" );

}

void tests::a_secure_request_trusts_the_pinned_certificate_only ( check& report ) {

	for ( int32_t way = 0; way < 2; way++ ) {

		web_server server;
		net::errands errands;
		net::errand_wish wish;
		stock::list < net::certificate > roots;
		secure_host host;

		secure_party ( host, roots );
		server.secret = &host;

		if ( !report.expect ( web_server_open ( server ), "a secure server listens on this computer" ) )
			return;

		wish.address = web_address ( server, "/counted" );
		wish.pinned = way == 0;
		wish.roots = roots;

		const net::errand& got = web_wait ( errands, net::errands_ask ( errands, wish, nullptr ), server );

		if ( way == 0 )
			report.expect ( web_told ( got, "hello" ), got.problem.empty ( ) ? "with its root pinned it answers, for its address" : got.problem.get ( ) );
		else
			report.expect ( got.problem == "nobody this computer trusts has signed its certificate" && server.asked.empty ( ), "without, this computer does not know who signed it, and no request is sent" );

	}

}

void tests::words_and_bytes_go_both_ways_over_a_socket ( check& report ) {

	web_server server;
	net::errands errands;
	const net::web_message* heard = nullptr;
	const uint8_t bytes [ 4 ] = { 9, 0, 8, 7 };
	int64_t until = os::clock_now ( ) + WEB_TEST_WAIT;

	if ( !report.expect ( web_server_open ( server ), "a server listens on this computer" ) )
		return;

	stock::text address = stock::writer ( ).add ( "ws://127.0.0.1:" ).number ( server.at.port ).add ( "/socket" ).take ( );
	int32_t number = web_get ( errands, address );

	if ( !report.expect ( web_wait ( errands, number, server ).state == net::errand_state::OPEN, "a socket opens" ) )
		return;

	report.expect ( net::errands_say ( errands, number, true, reinterpret_cast < const uint8_t* > ( "hello" ), 5 ) && net::errands_say ( errands, number, false, bytes, 4 ), "words and bytes are sent" );

	while ( !heard && os::clock_now ( ) < until ) {

		web_server_turn ( server );
		heard = net::errands_hear ( errands, number );

	}

	report.expect ( heard && heard->words && stock::equal ( reinterpret_cast < const char* > ( heard->bytes.data ( ) ), "hello" ), "the words come back, in order" );
	heard = nullptr;

	while ( !heard && os::clock_now ( ) < until ) {

		web_server_turn ( server );
		heard = net::errands_hear ( errands, number );

	}

	report.expect ( heard && !heard->words && heard->bytes.count ( ) == 5 && stock::bytes_equal ( heard->bytes.data ( ), bytes, 4 ), "and the bytes, zero and all" );

	while ( server.pongs < 2 && os::clock_now ( ) < until )
		web_server_turn ( server );

	report.same ( server.pongs, 2, "the server's questions between were answered" );
	net::errands_end ( errands, number );

	while ( !server.closing && os::clock_now ( ) < until )
		web_server_turn ( server );

	report.expect ( server.closing, "ending it says goodbye" );
	report.expect ( web_wait ( errands, web_get ( errands, stock::writer ( ).add ( "ws://127.0.0.1:" ).number ( server.at.port ).add ( "/counted" ).take ( ) ), server ).problem.starts ( "the server does not talk over sockets there" ), "a page is no socket" );

}

void tests::a_game_asks_the_web_from_a_system ( check& report ) {

	web_server server;
	play::play_state game;
	lathe::web_request wish;
	lathe::web_answer answer;
	int32_t number = 0;
	int64_t until = os::clock_now ( ) + WEB_TEST_WAIT;

	if ( !report.expect ( web_server_open ( server ), "a server listens on this computer" ) )
		return;

	stock::text address = web_address ( server, "/counted" );

	wish.address = address.get ( );
	report.expect ( play::asking_hear ( &game, lathe::web_act::ASK, number, &wish, nullptr ) && number > 0, "a request is given a number" );

	while ( play::asking_hear ( &game, lathe::web_act::LOOK, number, nullptr, &answer ) && answer.state == lathe::web_state::WAITING && os::clock_now ( ) < until )
		web_server_turn ( server );

	report.expect ( answer.state == lathe::web_state::DONE && answer.size == 5 && stock::equal ( answer.body, "hello" ) && stock::text ( answer.headers ).find ( "X-Kind: counted\n" ) > 0, "and by it the answer is found" );
	game.hearing.hushed = true;

	int32_t again = 0;

	report.expect ( !play::asking_hear ( &game, lathe::web_act::ASK, again, &wish, nullptr ), "a tick that is only guessed again asks nothing twice" );
	game.hearing.hushed = false;
	wish.headers = "Host: other";
	play::asking_hear ( &game, lathe::web_act::ASK, again, &wish, nullptr );
	play::asking_hear ( &game, lathe::web_act::LOOK, again, nullptr, &answer );
	report.expect ( answer.state == lathe::web_state::FAILED && stock::equal ( answer.problem, "a header is one the engine writes itself" ), "a request that cannot be sent says why" );
	play::asking_hear ( &game, lathe::web_act::END, number, nullptr, nullptr );
	report.expect ( !play::asking_hear ( &game, lathe::web_act::LOOK, number, nullptr, &answer ), "an ended one is gone" );

}

void tests::web_tests ( suite& into ) {

	into.add ( "web_addresses_are_read_and_followed", web_addresses_are_read_and_followed );
	into.add ( "web_answers_come_whole_however_they_are_cut", web_answers_come_whole_however_they_are_cut );
	into.add ( "packed_web_answers_are_unpacked", packed_web_answers_are_unpacked );
	into.add ( "damaged_web_answers_are_refused", damaged_web_answers_are_refused );
	into.add ( "socket_frames_match_rfc_6455", socket_frames_match_rfc_6455 );
	into.add ( "damaged_socket_frames_end_the_connection", damaged_socket_frames_end_the_connection );
	into.add ( "names_are_looked_up_from_replies_and_files", names_are_looked_up_from_replies_and_files );
	into.add ( "web_requests_are_answered_and_sent_on", web_requests_are_answered_and_sent_on );
	into.add ( "a_secure_request_trusts_the_pinned_certificate_only", a_secure_request_trusts_the_pinned_certificate_only );
	into.add ( "words_and_bytes_go_both_ways_over_a_socket", words_and_bytes_go_both_ways_over_a_socket );
	into.add ( "a_game_asks_the_web_from_a_system", a_game_asks_the_web_from_a_system );

}