#include "net/web/exchange/exchange.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool net::exchange_word ( const stock::text& of ) {

	for ( int32_t i = 0; i < of.size ( ); i++ ) {

		char letter = of [ i ];
		bool plain = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' );

		for ( const char* sign = "!#$%&'*+-.^_`|~"; *sign && !plain; sign++ )
			plain = letter == *sign;

		if ( !plain )
			return false;

	}

	return !of.empty ( );

}

const char* net::exchange_fields ( const char* lines, stock::list < web_field >& out ) {

	const char* ours [ 8 ] = { "Host", "Content-Length", "Transfer-Encoding", "Connection", "Upgrade", "Accept-Encoding", "Sec-WebSocket-Key", "Sec-WebSocket-Version" };

	while ( lines && *lines ) {

		int32_t size = 0;
		int32_t from = 0;
		web_field made;

		while ( lines [ size ] && lines [ size ] != '\n' )
			size++;

		stock::text line ( lines, size );
		int32_t colon = line.find ( ":" );

		lines += lines [ size ] ? size + 1 : size;

		if ( colon < 0 )
			return "a header has no colon";

		made.name = line.part ( 0, colon );

		for ( from = colon + 1; from < size && line [ from ] == ' '; from++ )
			;

		made.value = line.part ( from, size - from );

		if ( !exchange_word ( made.name ) )
			return "a header has a name no server would read";

		for ( int32_t i = 0; i < made.value.size ( ); i++ )
			if ( static_cast < uint8_t > ( made.value [ i ] ) < ' ' || made.value [ i ] == 0x7F )
				return "a header holds a letter that is not allowed there";

		for ( const char* one : ours )
			if ( stock::equal_folded ( made.name.get ( ), one ) )
				return "a header is one the engine writes itself";

		if ( out.count ( ) == EXCHANGE_FIELDS_MOST )
			return "there are too many headers";

		out.push ( stock::move ( made ) );

	}

	return nullptr;

}

void net::exchange_write ( const place& to, const exchange_wish& wish, const stock::text& socket_key, stock::list < uint8_t >& out ) {

	stock::writer head;
	bool part = false;

	for ( const web_field& one : wish.fields )
		part = part || stock::equal_folded ( one.name.get ( ), "Range" );

	head.add ( wish.method ).add ( " " ).add ( to.path ).add ( " HTTP/1.1\r\nHost: " ).add ( place_called ( to ) ).add ( "\r\n" );

	if ( to.socket )
		head.add ( "Connection: Upgrade\r\nUpgrade: websocket\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: " ).add ( socket_key ).add ( "\r\n" );
	else
		head.add ( "Connection: close\r\nAccept-Encoding: " ).add ( part ? "identity" : "gzip" ).add ( "\r\n" );

	if ( !wish.body.empty ( ) || wish.method == "POST" || wish.method == "PUT" || wish.method == "PATCH" )
		head.add ( "Content-Length: " ).number ( wish.body.count ( ) ).add ( "\r\n" );

	for ( const web_field& one : wish.fields )
		head.add ( one.name ).add ( ": " ).add ( one.value ).add ( "\r\n" );

	head.add ( "\r\n" );
	out.add ( reinterpret_cast < const uint8_t* > ( head.get ( ) ), head.size ( ) );
	out.add ( wish.body.data ( ), wish.body.count ( ) );

}

const stock::text* net::exchange_field ( const exchange& of, const char* name ) {

	for ( const web_field& one : of.fields )
		if ( stock::equal_folded ( one.name.get ( ), name ) )
			return &one.value;

	return nullptr;

}

void net::exchange_done ( exchange& of ) {

	const stock::text* packed = exchange_field ( of, "Content-Encoding" );
	stock::list < uint8_t > whole;

	of.step = exchange_step::DONE;

	if ( !packed || of.body.empty ( ) || stock::equal_folded ( packed->get ( ), "identity" ) )
		return;

	if ( !stock::equal_folded ( packed->get ( ), "gzip" ) && !stock::equal_folded ( packed->get ( ), "x-gzip" ) ) {

		exchange_fail ( of, "the answer is packed in a way that was not asked for" );

		return;

	}

	stock::inflate_error error = stock::inflate_gzip ( of.body.data ( ), of.body.count ( ), whole, of.most );

	if ( error == stock::inflate_error::NONE )
		of.body = stock::move ( whole );
	else
		exchange_fail ( of, error == stock::inflate_error::TOO_LARGE ? "the answer is larger than was allowed" : "the packed answer is damaged" );

}

bool net::exchange_fail ( exchange& of, const char* why ) {

	of.step = exchange_step::FAILED;
	of.problem = stock::text ( why );

	return false;

}

bool net::exchange_number ( const stock::text& from, uint32_t base, int64_t& out ) {

	int64_t value = 0;

	if ( from.empty ( ) || from.size ( ) > 15 )
		return false;

	for ( int32_t i = 0; i < from.size ( ); i++ ) {

		char letter = stock::lower ( from [ i ] );
		uint32_t digit = letter >= '0' && letter <= '9' ? static_cast < uint32_t > ( letter - '0' ) : letter >= 'a' && letter <= 'f' ? static_cast < uint32_t > ( letter - 'a' ) + 10 : 99;

		if ( digit >= base )
			return false;

		value = value * base + digit;

	}

	out = value;

	return true;

}

int32_t net::exchange_feed ( exchange& of, const uint8_t* bytes, int32_t size ) {

	int32_t at = 0;

	while ( at < size && of.step != exchange_step::DONE && of.step != exchange_step::FAILED ) {

		if ( of.step == exchange_step::COUNTED || of.step == exchange_step::CHUNK || of.step == exchange_step::OPEN ) {

			int32_t step = of.step == exchange_step::OPEN ? size - at : static_cast < int32_t > ( stock::min ( of.left, static_cast < int64_t > ( size - at ) ) );

			if ( of.body.count ( ) + static_cast < int64_t > ( step ) > of.most ) {

				exchange_fail ( of, "the answer is larger than was allowed" );

				break;

			}

			of.body.add ( bytes + at, step );
			of.left -= step;
			at += step;

			if ( of.step == exchange_step::OPEN || of.left > 0 )
				continue;

			if ( of.step == exchange_step::COUNTED )
				exchange_done ( of );
			else
				of.step = exchange_step::CHUNK_END;

			continue;

		}

		char letter = static_cast < char > ( bytes [ at++ ] );

		if ( letter == '\n' ) {

			if ( !of.line.empty ( ) && of.line.back ( ) == '\r' )
				of.line.pop ( );

			exchange_line ( of );
			of.line.clear ( );

			continue;

		}

		of.line.push ( letter );

		if ( ++of.head_bytes > EXCHANGE_HEAD_MOST || ( of.step == exchange_step::CHUNK_SIZE && of.line.count ( ) > EXCHANGE_CHUNK_LINE_MOST ) )
			exchange_fail ( of, "the server's answer has no end to its headers" );

	}

	return at;

}

bool net::exchange_line ( exchange& of ) {

	stock::text line ( of.line.data ( ), of.line.count ( ) );

	if ( of.step == exchange_step::HEAD )
		return exchange_head_line ( of, line );

	if ( of.step == exchange_step::CHUNK_END ) {

		of.step = exchange_step::CHUNK_SIZE;

		return line.empty ( ) || exchange_fail ( of, "the answer is broken up wrongly" );

	}

	if ( of.step == exchange_step::TRAILER ) {

		if ( line.empty ( ) )
			exchange_done ( of );

		return of.step != exchange_step::FAILED;

	}

	int32_t end = 0;

	while ( end < line.size ( ) && line [ end ] != ';' && line [ end ] != ' ' && line [ end ] != '\t' )
		end++;

	if ( !exchange_number ( line.part ( 0, end ), 16, of.left ) )
		return exchange_fail ( of, "the answer is broken up wrongly" );

	of.head_bytes = 0;
	of.step = of.left == 0 ? exchange_step::TRAILER : exchange_step::CHUNK;

	return true;

}

bool net::exchange_head_line ( exchange& of, const stock::text& line ) {

	if ( of.status == 0 ) {

		int64_t status = 0;

		if ( !line.starts ( "HTTP/1." ) || line.size ( ) < 12 || line [ 8 ] != ' ' || ( line.size ( ) > 12 && line [ 12 ] != ' ' ) || !exchange_number ( line.part ( 9, 3 ), 10, status ) || status < 100 )
			return exchange_fail ( of, "what answers there is no web server" );

		of.status = static_cast < int32_t > ( status );

		return true;

	}

	if ( line.empty ( ) ) {

		if ( of.status >= 200 || of.status == 101 )
			return exchange_begin_body ( of );

		of.status = 0;
		of.fields.clear ( );

		return true;

	}

	int32_t colon = line.find ( ":" );
	int32_t from = colon + 1;
	int32_t until = line.size ( );
	web_field made;

	made.name = line.part ( 0, stock::max ( colon, 0 ) );

	while ( from < until && ( line [ from ] == ' ' || line [ from ] == '\t' ) )
		from++;

	while ( until > from && ( line [ until - 1 ] == ' ' || line [ until - 1 ] == '\t' ) )
		until--;

	made.value = line.part ( from, until - from );

	if ( !exchange_word ( made.name ) || of.fields.count ( ) == EXCHANGE_FIELDS_MOST )
		return exchange_fail ( of, "the server's answer has headers that cannot be read" );

	of.fields.push ( stock::move ( made ) );

	return true;

}

bool net::exchange_begin_body ( exchange& of ) {

	const stock::text* coded = exchange_field ( of, "Transfer-Encoding" );
	const stock::text* counted = exchange_field ( of, "Content-Length" );

	of.head_bytes = 0;

	if ( of.bare || of.status == 101 || of.status == 204 || of.status == 304 ) {

		of.step = exchange_step::DONE;

		return true;

	}

	if ( coded && ( counted || !stock::equal_folded ( coded->get ( ), "chunked" ) ) )
		return exchange_fail ( of, "the answer is packed in a way that was not asked for" );

	of.step = coded ? exchange_step::CHUNK_SIZE : exchange_step::OPEN;

	if ( !counted )
		return true;

	for ( const web_field& one : of.fields )
		if ( stock::equal_folded ( one.name.get ( ), "Content-Length" ) && one.value != *counted )
			return exchange_fail ( of, "the answer gives two lengths" );

	if ( !exchange_number ( *counted, 10, of.left ) )
		return exchange_fail ( of, "the answer's length is no number" );

	if ( of.left > of.most )
		return exchange_fail ( of, "the answer is larger than was allowed" );

	of.step = of.left == 0 ? exchange_step::DONE : exchange_step::COUNTED;

	return true;

}

void net::exchange_end ( exchange& of, bool goodbye ) {

	if ( of.step == exchange_step::OPEN && goodbye )
		exchange_done ( of );
	else if ( of.step != exchange_step::DONE && of.step != exchange_step::FAILED )
		exchange_fail ( of, "the connection ended before the whole answer had come" );

}