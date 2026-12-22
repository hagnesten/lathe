#include "content/fetching/web/web.h"
#include "os/network/naming/naming.h"
#include "os/network/steady/steady.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

bool content::web_is ( const stock::text& address ) {

	int32_t mark = address.find ( "://" );
	stock::text scheme = address.part ( 0, stock::max ( mark, 0 ) );

	return stock::equal_folded ( scheme.get ( ), "http" ) || stock::equal_folded ( scheme.get ( ), "https" );

}

bool content::web_read ( const stock::text& address, net::place& out, stock::text& why ) {

	if ( web_is ( address ) && net::place_read ( address, out ) )
		return true;

	why = stock::writer ( ).add ( address ).add ( " is no web address; write it as " WEB_START "files.example.com/game" ).take ( );

	return false;

}

stock::text content::web_join ( const stock::text& folder, const stock::text& name ) {

	stock::writer made;

	made.add ( folder ).add ( folder.ends ( "/" ) ? "" : "/" );

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		uint8_t letter = static_cast < uint8_t > ( name [ i ] );
		bool plain = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' ) || letter == '-' || letter == '_' || letter == '.' || letter == '/';

		if ( plain )
			made.letter ( static_cast < char > ( letter ) );
		else
			made.letter ( '%' ).hex ( letter, 2 );

	}

	return made.take ( );

}

content::web_said content::web_get ( const stock::text& address, int64_t from, const web_sink& sink, const stock::atomic < int32_t >* stop, stock::text& why ) {

	net::exchange_wish asked;
	net::place to;

	if ( !web_read ( address, to, why ) )
		return web_said::REFUSED;

	for ( int32_t moves = 0; moves <= ERRANDS_ONWARD_MOST; moves++ ) {

		net::errand_line line;
		net::exchange got;
		stock::text problem;
		web_said said = web_get_one ( to, line, got, from, sink, stop, why );

		net::line_close ( line );

		if ( said != web_said::REFUSED || !net::errand_onward ( got, to, asked, problem ) ) {

			why = problem.empty ( ) ? why : problem;

			return said;

		}

		why = stock::text ( );

	}

	why = stock::writer ( ).add ( address ).add ( " moves on and on" ).take ( );

	return web_said::REFUSED;

}

bool content::web_connect ( const net::place& to, net::errand_line& line, const stock::atomic < int32_t >* stop ) {

	stock::list < os::net_address > found;
	os::socket_error said = os::socket_error::REFUSED;

	if ( !os::naming_find ( to.host, found ) ) {

		line.problem = stock::writer ( ).add ( "no server is named " ).add ( to.host ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < found.count ( ) && said != os::socket_error::NONE && ( !stop || stop->load ( ) == 0 ); i++ )
		said = os::steady_connect ( line.stream, os::address_moved ( found [ i ], to.port ), WEB_CONNECT, stop );

	if ( said != os::socket_error::NONE ) {

		line.problem = stock::writer ( ).add ( to.host ).add ( " does not answer" ).take ( );

		return false;

	}

	line.secured = to.secure;

	return !to.secure || net::secure_start ( line.secure, to.host, nullptr, os::calendar_now ( ) );

}

bool content::web_begin ( const net::exchange& got, const web_sink& sink ) {

	const stock::text* part = got.status == 206 ? net::exchange_field ( got, "Content-Range" ) : nullptr;
	const stock::text* counted = net::exchange_field ( got, "Content-Length" );
	int32_t line = part && part->starts ( "bytes " ) ? part->find ( "-" ) : -1;
	int64_t from = 0;
	int64_t size = -1;

	if ( got.status == 206 && ( line < 6 || !net::exchange_number ( part->part ( 6, line - 6 ), 10, from ) ) )
		from = -1;

	if ( counted && net::exchange_number ( *counted, 10, size ) )
		size += stock::max ( from, static_cast < int64_t > ( 0 ) );

	return sink.start ( sink.given, from, size );

}

content::web_said content::web_get_one ( const net::place& to, net::errand_line& line, net::exchange& got, int64_t from, const web_sink& sink, const stock::atomic < int32_t >* stop, stock::text& why ) {

	net::exchange_wish asked;
	stock::list < uint8_t > sent;
	int64_t moved = os::clock_now ( );
	bool begun = false;
	bool kept = true;
	bool late = false;

	got.most = WEB_SIZE_MOST;
	asked.fields.push ( net::web_field { stock::text ( "User-Agent" ), stock::text ( "Lathe" ) } );

	if ( from > 0 )
		asked.fields.push ( net::web_field { stock::text ( "Range" ), stock::writer ( ).add ( "bytes=" ).number ( from ).add ( "-" ).take ( ) } );

	bool there = web_connect ( to, line, stop );

	if ( there ) {

		net::exchange_write ( to, asked, stock::text ( ), sent );
		net::line_send ( line, sent.data ( ), sent.count ( ) );

	}

	while ( there && kept && !late && got.step != net::exchange_step::DONE && got.step != net::exchange_step::FAILED && ( !stop || stop->load ( ) == 0 ) ) {

		net::line_turn ( line, WEB_LOOK );

		if ( !line.got.empty ( ) )
			moved = os::clock_now ( );

		late = os::clock_now ( ) - moved > WEB_STUCK;
		net::secure_drop ( line.got, net::exchange_feed ( got, line.got.data ( ), line.got.count ( ) ) );

		if ( line.ended )
			net::exchange_end ( got, line.goodbye );

		if ( ( got.status != 200 && got.status != 206 ) || got.step == net::exchange_step::HEAD ) {

			got.body.clear ( );

			continue;

		}

		if ( !begun && ( got.step != net::exchange_step::FAILED || !got.body.empty ( ) ) ) {

			begun = true;
			kept = web_begin ( got, sink );

		}

		if ( kept && !got.body.empty ( ) )
			kept = sink.take ( sink.given, got.body.data ( ), got.body.count ( ) );

		if ( !got.body.empty ( ) )
			moved = os::clock_now ( );

		got.body.clear ( );

	}

	if ( stop && stop->load ( ) != 0 )
		return web_said::STOPPED;

	if ( !kept )
		return web_said::FULL;

	if ( got.step == net::exchange_step::DONE && begun )
		return web_said::FINE;

	if ( got.step == net::exchange_step::DONE ) {

		why = stock::writer ( ).add ( to.host ).add ( " answered " ).number ( got.status ).add ( got.status == 404 ? ", not found, for " : " for " ).add ( to.path ).take ( );

		return got.status >= 500 || got.status == 408 || got.status == 429 ? web_said::AWAY : web_said::REFUSED;

	}

	if ( !line.problem.empty ( ) )
		why = line.problem;
	else if ( line.ended || late || !there )
		why = stock::writer ( ).add ( "the connection to " ).add ( to.host ).add ( late ? " took too long" : begun ? " broke off" : " failed" ).take ( );
	else
		why = stock::writer ( ).add ( to.host ).add ( ": " ).add ( got.problem ).take ( );

	return line.ended || late || !there ? web_said::AWAY : web_said::REFUSED;

}