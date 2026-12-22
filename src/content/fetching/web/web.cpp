#include "content/fetching/web/web.h"
#include "os/network/names/names.h"
#include "os/network/steady/steady.h"
#include "stock/essentials/basics/basics.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool content::web_read ( const stock::text& address, web_place& out, stock::text& why ) {

	int32_t start = stock::length ( WEB_START );
	stock::text rest = address.starts ( WEB_START ) ? address.part ( start, address.size ( ) - start ) : stock::text ( );
	int32_t slash = rest.find ( "/" );
	stock::text host = slash < 0 ? rest : rest.part ( 0, slash );
	int32_t colon = host.find_last ( ':' );
	bool six = host.starts ( "[" );

	out = web_place ( );
	out.path = slash < 0 ? stock::text ( "/" ) : rest.part ( slash, rest.size ( ) - slash );

	if ( address.starts ( WEB_START_SEALED ) ) {

		why = stock::writer ( ).add ( address ).add ( " starts with https, which Lathe does not speak yet; what comes over http is checked against the game's own list" ).take ( );

		return false;

	}

	bool fine = !host.empty ( ) && address.size ( ) <= WEB_ADDRESS_MOST;

	for ( int32_t i = 0; i < address.size ( ); i++ )
		fine = fine && address [ i ] > ' ' && address [ i ] < 127;

	if ( colon >= 0 && ( !six || colon > host.find ( "]" ) ) ) {

		fine = fine && os::address_parse_port ( host.get ( ) + colon + 1, host.size ( ) - colon - 1, out.port );
		host = host.part ( 0, colon );

	}

	os::net_address ignored;

	out.host = six && host.ends ( "]" ) ? host.part ( 1, host.size ( ) - 2 ) : host;

	if ( fine && ( os::names_fine ( out.host ) || os::address_parse ( out.host.get ( ), out.host.size ( ), ignored ) ) )
		return true;

	why = stock::writer ( ).add ( address ).add ( " is no web address; write it as " WEB_START "files.example.com/game" ).take ( );

	return false;

}

stock::text content::web_moved ( const web_place& from, const stock::text& to ) {

	if ( to.starts ( WEB_START ) || to.starts ( WEB_START_SEALED ) )
		return to;

	stock::writer made;

	if ( to.starts ( "//" ) )
		return made.add ( "http:" ).add ( to ).take ( );

	bool six = from.host.find ( ":" ) >= 0;

	made.add ( WEB_START ).add ( six ? "[" : "" ).add ( from.host ).add ( six ? "]:" : ":" ).number ( from.port );

	if ( to.starts ( "/" ) )
		return made.add ( to ).take ( );

	int32_t question = from.path.find ( "?" );
	stock::text path = question < 0 ? from.path : from.path.part ( 0, question );

	return made.add ( path.part ( 0, path.find_last ( '/' ) + 1 ) ).add ( to ).take ( );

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

stock::text content::web_ask ( const web_place& at, int64_t from ) {

	stock::writer made;
	bool six = at.host.find ( ":" ) >= 0;

	made.add ( "GET " ).add ( at.path ).add ( " HTTP/1.1\r\nHost: " ).add ( six ? "[" : "" ).add ( at.host ).add ( six ? "]" : "" );

	if ( at.port != WEB_PORT )
		made.letter ( ':' ).number ( at.port );

	made.add ( "\r\nUser-Agent: Lathe\r\nAccept: */*\r\nAccept-Encoding: identity\r\nConnection: close\r\n" );

	if ( from > 0 )
		made.add ( "Range: bytes=" ).number ( from ).add ( "-\r\n" );

	return made.add ( "\r\n" ).take ( );

}

bool content::web_digits ( const char* letters, int32_t size, int64_t& out ) {

	uint64_t value = 0;
	stock::scanned read = stock::scan_natural ( letters, size, value );

	if ( !read.fine || read.used != size || size == 0 || value > static_cast < uint64_t > ( WEB_SIZE_MOST ) )
		return false;

	out = static_cast < int64_t > ( value );

	return true;

}

void content::web_line ( web_answer& answer ) {

	stock::text line ( answer.line.data ( ), answer.line.count ( ) );
	bool fine = true;

	answer.line.clear ( );

	if ( answer.first ) {

		int64_t status = 0;

		answer.first = false;

		if ( !line.starts ( "HTTP/1." ) || line.size ( ) < 12 || line [ 8 ] != ' ' || !web_digits ( line.get ( ) + 9, 3, status ) || status < 100 )
			answer.stage = web_stage::BAD;

		answer.status = static_cast < int32_t > ( status );

		return;

	}

	if ( line.empty ( ) ) {

		web_head_end ( answer );

		return;

	}

	int32_t colon = line.find ( ":" );

	if ( colon <= 0 )
		return;

	stock::text name = line.part ( 0, colon );
	int32_t from = colon + 1;
	int32_t to = line.size ( );

	while ( from < to && ( line [ from ] == ' ' || line [ from ] == '\t' ) )
		from++;

	while ( to > from && ( line [ to - 1 ] == ' ' || line [ to - 1 ] == '\t' ) )
		to--;

	stock::text value = line.part ( from, to - from );

	if ( stock::equal_folded ( name.get ( ), "Content-Length" ) ) {

		int64_t size = 0;

		fine = web_digits ( value.get ( ), value.size ( ), size ) && ( answer.size < 0 || answer.size == size );
		answer.size = size;

	} else if ( stock::equal_folded ( name.get ( ), "Transfer-Encoding" ) ) {

		answer.chunked = stock::equal_folded ( value.get ( ), "chunked" );
		fine = answer.chunked || stock::equal_folded ( value.get ( ), "identity" );

	} else if ( stock::equal_folded ( name.get ( ), "Content-Encoding" ) ) {

		fine = stock::equal_folded ( value.get ( ), "identity" );

	} else if ( stock::equal_folded ( name.get ( ), "Location" ) ) {

		answer.moved = value;

	} else if ( stock::equal_folded ( name.get ( ), "Content-Range" ) && value.starts ( "bytes " ) && value.find ( "-" ) > 6 ) {

		fine = web_digits ( value.get ( ) + 6, value.find ( "-" ) - 6, answer.from );

	}

	if ( !fine )
		answer.stage = web_stage::BAD;

}

void content::web_head_end ( web_answer& answer ) {

	if ( answer.status < 200 ) {

		int32_t head = answer.head;

		answer = web_answer ( );
		answer.head = head;

		return;

	}

	if ( answer.status == 204 || answer.status == 304 || ( !answer.chunked && answer.size == 0 ) ) {

		answer.stage = web_stage::DONE;

	} else if ( answer.chunked ) {

		answer.size = -1;
		answer.stage = web_stage::CHUNK_SIZE;

	} else {

		answer.left = answer.size;
		answer.stage = web_stage::BODY;

	}

}

int32_t content::web_feed ( web_answer& answer, const uint8_t* bytes, int32_t size, const uint8_t*& body, int32_t& body_size ) {

	int32_t at = 0;

	body = nullptr;
	body_size = 0;

	while ( at < size && answer.stage != web_stage::DONE && answer.stage != web_stage::BAD ) {

		if ( answer.stage == web_stage::BODY || answer.stage == web_stage::CHUNK ) {

			int64_t part = answer.left < 0 ? size - at : stock::min ( answer.left, static_cast < int64_t > ( size - at ) );

			body = bytes + at;
			body_size = static_cast < int32_t > ( part );

			if ( answer.left >= 0 )
				answer.left -= part;

			if ( answer.left == 0 )
				answer.stage = answer.stage == web_stage::BODY ? web_stage::DONE : web_stage::CHUNK_END;

			return at + body_size;

		}

		char letter = static_cast < char > ( bytes [ at++ ] );
		bool heading = answer.stage == web_stage::HEAD || answer.stage == web_stage::TAIL;

		if ( heading && ++answer.head > WEB_HEAD_MOST )
			answer.stage = web_stage::BAD;

		if ( letter != '\n' ) {

			answer.line.push ( letter );

			if ( !heading && answer.line.count ( ) > WEB_LINE_MOST )
				answer.stage = web_stage::BAD;

			continue;

		}

		if ( !answer.line.empty ( ) && answer.line.back ( ) == '\r' )
			answer.line.pop ( );

		if ( answer.stage == web_stage::HEAD ) {

			web_line ( answer );

		} else if ( answer.stage == web_stage::TAIL ) {

			answer.stage = answer.line.empty ( ) ? web_stage::DONE : web_stage::TAIL;
			answer.line.clear ( );

		} else if ( answer.stage == web_stage::CHUNK_END ) {

			answer.stage = answer.line.empty ( ) ? web_stage::CHUNK_SIZE : web_stage::BAD;

		} else {

			uint64_t left = 0;
			stock::scanned read = stock::scan_hex ( answer.line.data ( ), answer.line.count ( ), left );
			bool ended = read.used == answer.line.count ( ) || ( read.used < answer.line.count ( ) && ( answer.line [ read.used ] == ';' || answer.line [ read.used ] == ' ' ) );

			answer.stage = !read.fine || !ended || left > static_cast < uint64_t > ( WEB_SIZE_MOST ) ? web_stage::BAD : left == 0 ? web_stage::TAIL : web_stage::CHUNK;
			answer.left = static_cast < int64_t > ( left );
			answer.line.clear ( );

		}

	}

	return at;

}

content::web_said content::web_get ( const stock::text& address, int64_t from, const web_sink& sink, const stock::atomic < int32_t >* stop, stock::text& why ) {

	stock::text here = address;

	for ( int32_t moves = 0; moves <= WEB_MOVES_MOST; moves++ ) {

		web_place at;
		stock::text moved;

		if ( !web_read ( here, at, why ) )
			return web_said::REFUSED;

		web_said said = web_get_one ( at, from, sink, stop, moved, why );

		if ( said != web_said::FINE || moved.empty ( ) )
			return said;

		here = web_moved ( at, moved );

	}

	why = stock::writer ( ).add ( address ).add ( " moves on and on" ).take ( );

	return web_said::REFUSED;

}

content::web_said content::web_get_one ( const web_place& at, int64_t from, const web_sink& sink, const stock::atomic < int32_t >* stop, stock::text& moved, stock::text& why ) {

	os::net_address to;
	os::tcp_socket socket;
	web_answer answer;
	stock::list < uint8_t > held;
	stock::text asked = web_ask ( at, from );
	bool begun = false;
	bool kept = true;

	if ( !os::names_find ( at.host, to ) ) {

		why = stock::writer ( ).add ( "no server is named " ).add ( at.host ).take ( );

		return web_said::AWAY;

	}

	to.port = at.port;

	os::socket_error said = os::steady_connect ( socket, to, WEB_CONNECT, stop );

	if ( said == os::socket_error::NONE )
		said = os::steady_send ( socket, asked.get ( ), asked.size ( ), WEB_STUCK, stop );

	held.resize ( WEB_CHUNK );

	while ( said == os::socket_error::NONE && kept && answer.stage != web_stage::DONE && answer.stage != web_stage::BAD ) {

		int32_t got = 0;

		said = os::steady_receive ( socket, held.data ( ), WEB_CHUNK, got, WEB_STUCK, stop );

		for ( int32_t used = 0; said == os::socket_error::NONE && kept && used < got; ) {

			const uint8_t* body = nullptr;
			int32_t size = 0;
			int32_t part = web_feed ( answer, held.data ( ) + used, got - used, body, size );

			used += part;

			if ( answer.stage == web_stage::HEAD || answer.stage == web_stage::BAD )
				break;

			if ( answer.status != 200 && answer.status != 206 ) {

				said = os::socket_error::ENDED;

				break;

			}

			if ( !begun ) {

				begun = true;
				kept = sink.start ( sink.given, answer.status == 206 ? answer.from : 0, answer.size < 0 ? -1 : answer.size + ( answer.status == 206 ? answer.from : 0 ) );

			}

			if ( kept && size > 0 )
				kept = sink.take ( sink.given, body, size );

			if ( part == 0 )
				break;

		}

	}

	os::tcp_close ( socket );

	if ( stop && stop->load ( ) != 0 )
		return web_said::STOPPED;

	if ( !kept )
		return web_said::FULL;

	if ( answer.status >= 300 && answer.status < 400 && !answer.moved.empty ( ) ) {

		moved = answer.moved;

		return web_said::FINE;

	}

	if ( answer.stage == web_stage::DONE && begun )
		return web_said::FINE;

	if ( answer.stage == web_stage::BODY && answer.left < 0 && begun && said == os::socket_error::ENDED )
		return web_said::FINE;

	if ( answer.status >= 400 || ( answer.status != 0 && !begun && answer.stage != web_stage::HEAD && answer.stage != web_stage::BAD ) ) {

		why = stock::writer ( ).add ( at.host ).add ( " answered " ).number ( answer.status ).add ( answer.status == 404 ? ", not found, for " : " for " ).add ( at.path ).take ( );

		return answer.status >= 500 || answer.status == 408 || answer.status == 429 ? web_said::AWAY : web_said::REFUSED;

	}

	if ( answer.stage == web_stage::BAD ) {

		why = stock::writer ( ).add ( at.host ).add ( " answered in a way Lathe cannot read" ).take ( );

		return web_said::REFUSED;

	}

	why = stock::writer ( ).add ( "the connection to " ).add ( at.host ).add ( said == os::socket_error::TIMED_OUT ? " took too long" : begun ? " broke off" : " failed" ).take ( );

	return web_said::AWAY;

}