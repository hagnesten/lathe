#include "os/network/naming/naming.h"
#include "stock/essentials/endian/endian.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "os/files/files/files.h"
#include "os/network/sockets/sockets.h"
#include "os/random/entropy/entropy.h"
#include "os/time/clock/clock.h"
#include "os/windows/sockets/sockets.h"

bool os::naming_allows ( const stock::text& name ) {

	int32_t label = 0;

	if ( name.empty ( ) || name.size ( ) > NAMING_NAME_MOST )
		return false;

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		char letter = name [ i ];
		bool plain = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' ) || letter == '-' || letter == '_';

		if ( letter == '.' ? label == 0 : !plain || label == NAMING_LABEL_MOST )
			return false;

		label = letter == '.' ? 0 : label + 1;

	}

	return true;

}

void os::naming_ask ( const stock::text& name, uint16_t number, uint16_t kind, stock::list < uint8_t >& out ) {

	uint8_t header [ 12 ] = { 0, 0, 1, 0, 0, 1 };
	uint8_t end [ 4 ] = { 0, 0, 0, 1 };
	int32_t from = 0;

	stock::write_be16 ( header, number );
	stock::write_be16 ( end, kind );
	out.add ( header, 12 );

	while ( from < name.size ( ) ) {

		int32_t dot = name.find ( ".", from );
		int32_t until = dot < 0 ? name.size ( ) : dot;

		out.push ( static_cast < uint8_t > ( until - from ) );
		out.add ( reinterpret_cast < const uint8_t* > ( name.get ( ) + from ), until - from );
		from = until + 1;

	}

	out.push ( 0 );
	out.add ( end, 4 );

}

bool os::naming_name ( const uint8_t* bytes, int32_t size, int32_t& at, stock::text& out ) {

	char letters [ NAMING_NAME_MOST + 1 ];
	int32_t used = 0;
	int32_t here = at;
	bool jumped = false;

	for ( int32_t links = 0; here < size; ) {

		int32_t length = bytes [ here++ ];

		if ( length == 0 ) {

			at = jumped ? at : here;
			out.set ( letters, used );

			return true;

		}

		if ( ( length & 0xC0 ) == 0xC0 ) {

			if ( here >= size || ++links > NAMING_LINKS_MOST )
				return false;

			int32_t to = ( length & 0x3F ) << 8 | bytes [ here++ ];

			at = jumped ? at : here;
			jumped = true;
			here = to;

			continue;

		}

		if ( length > NAMING_LABEL_MOST || length > size - here || used + length + 1 > NAMING_NAME_MOST )
			return false;

		if ( used > 0 )
			letters [ used++ ] = '.';

		stock::bytes_copy ( letters + used, bytes + here, length );

		for ( int32_t i = 0; i < length; i++ )
			if ( letters [ used + i ] == 0 )
				return false;

		used += length;
		here += length;

	}

	return false;

}

bool os::naming_read ( const uint8_t* bytes, int32_t size, const stock::text& name, uint16_t number, uint16_t kind, stock::list < net_address >& out ) {

	stock::text wanted = name;
	stock::text said;
	int32_t at = 12;

	if ( size < 12 || stock::read_be16 ( bytes ) != number || ( bytes [ 2 ] & 0xF8 ) != 0x80 || ( ( bytes [ 3 ] & 0x0F ) != 0 && ( bytes [ 3 ] & 0x0F ) != NAMING_UNKNOWN ) || stock::read_be16 ( bytes + 4 ) != 1 )
		return false;

	if ( !naming_name ( bytes, size, at, said ) || !stock::equal_folded ( said.get ( ), name.get ( ) ) || size - at < 4 || stock::read_be16 ( bytes + at ) != kind || stock::read_be16 ( bytes + at + 2 ) != 1 )
		return false;

	at += 4;

	for ( int32_t left = stock::read_be16 ( bytes + 6 ); left > 0; left-- ) {

		net_address found;

		if ( !naming_name ( bytes, size, at, said ) || size - at < 10 )
			break;

		int32_t held = stock::read_be16 ( bytes + at );
		int32_t length = stock::read_be16 ( bytes + at + 8 );
		int32_t inside = at + 10;

		if ( length > size - inside )
			break;

		at = inside + length;

		if ( !stock::equal_folded ( said.get ( ), wanted.get ( ) ) )
			continue;

		if ( held == NAMING_KIND_ALIAS && !naming_name ( bytes, size, inside, wanted ) )
			break;

		if ( held != kind || length != ( kind == NAMING_KIND_V4 ? 4 : 16 ) || out.count ( ) >= NAMING_FOUND_MOST )
			continue;

		found.family = kind == NAMING_KIND_V4 ? address_family::V4 : address_family::V6;
		stock::bytes_copy ( found.bytes, bytes + inside, length );
		out.push ( found );

	}

	return true;

}

bool os::naming_word ( const char* letters, int32_t size, int32_t& at, stock::text& out ) {

	while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == '\t' || letters [ at ] == '\r' ) )
		at++;

	int32_t from = at;

	while ( at < size && letters [ at ] > ' ' && letters [ at ] != '#' )
		at++;

	out.set ( letters + from, at - from );

	return at > from;

}

bool os::naming_line_end ( const char* letters, int32_t size, int32_t& at ) {

	while ( at < size && letters [ at ] != '\n' )
		at++;

	return ++at < size;

}

void os::naming_hosts ( const char* letters, int32_t size, const stock::text& name, stock::list < net_address >& out ) {

	int32_t at = 0;

	do {

		stock::text word;
		net_address found;

		if ( !naming_word ( letters, size, at, word ) || !address_parse ( word.get ( ), found ) )
			continue;

		while ( naming_word ( letters, size, at, word ) )
			if ( stock::equal_folded ( word.get ( ), name.get ( ) ) && out.count ( ) < NAMING_FOUND_MOST )
				out.push ( found );

	} while ( naming_line_end ( letters, size, at ) );

}

void os::naming_servers ( const char* letters, int32_t size, stock::list < net_address >& out ) {

	int32_t at = 0;

	do {

		stock::text word;
		net_address found;

		if ( naming_word ( letters, size, at, word ) && word == "nameserver" && naming_word ( letters, size, at, word ) && address_parse ( word.get ( ), found ) && out.count ( ) < NAMING_SERVERS_MOST )
			out.push ( address_moved ( found, NAMING_PORT ) );

	} while ( naming_line_end ( letters, size, at ) );

}

void os::naming_endings ( const char* letters, int32_t size, const stock::text& name, stock::list < stock::text >& out ) {

	int32_t at = 0;

	do {

		stock::text word;

		if ( name.find ( "." ) >= 0 || !naming_word ( letters, size, at, word ) || !( word == "search" || word == "domain" ) )
			continue;

		while ( out.count ( ) < NAMING_ENDINGS_MOST && naming_word ( letters, size, at, word ) ) {

			stock::text whole = stock::writer ( ).add ( name ).letter ( '.' ).add ( word ).take ( );

			if ( naming_allows ( whole ) )
				out.push ( whole );

		}

	} while ( naming_line_end ( letters, size, at ) );

	out.push ( name );

}

bool os::naming_ask_server ( const net_address& server, const stock::text& name, uint16_t kind, stock::list < net_address >& out ) {

	udp_socket socket;
	udp_socket* waited = &socket;
	stock::list < uint8_t > asked;
	uint8_t reply [ NAMING_REPLY_MOST ];
	uint16_t number = 0;

	if ( !entropy_fill ( &number, 2 ) || udp_open ( socket, address_toward ( server ) ) != socket_error::NONE )
		return false;

	naming_ask ( name, number, kind, asked );

	bool answered = false;
	int64_t until = clock_now ( ) + NAMING_WAIT;

	udp_send ( socket, server, asked.data ( ), asked.count ( ) );

	while ( !answered && clock_now ( ) < until ) {

		net_address from;
		bool ready = false;
		int32_t got = 0;

		udp_wait ( &waited, 1, until - clock_now ( ), &ready );

		if ( ready && udp_receive ( socket, reply, NAMING_REPLY_MOST, got, from ) == socket_error::NONE && address_same ( from, server ) )
			answered = naming_read ( reply, got, name, number, kind, out );

	}

	udp_close ( socket );

	return answered;

}

bool os::naming_find ( const stock::text& name, stock::list < net_address >& out ) {

	net_address given;

	if ( address_parse ( name.get ( ), given ) ) {

		out.push ( given );

		return true;

	}

	if ( stock::equal_folded ( name.get ( ), "localhost" ) ) {

		out.push ( address_loopback ( address_family::V4, 0 ) );
		out.push ( address_loopback ( address_family::V6, 0 ) );

		return true;

	}

	if ( naming_allows ( name ) )
		naming_look ( name, out );

	return !out.empty ( );

}

#if defined ( _WIN32 )

void os::naming_look ( const stock::text& name, stock::list < net_address >& out ) {

	stock::list < wchar_t > wide;
	win32_name_answer wish = { };
	win32_name_answer* found = nullptr;

	wish.kind = WIN32_SOCK_STREAM;
	stock::widen ( name.get ( ), name.size ( ), wide );

	if ( !sockets_start ( ) || GetAddrInfoW ( wide.data ( ), nullptr, &wish, &found ) != 0 )
		return;

	for ( const win32_name_answer* one = found; one && out.count ( ) < NAMING_FOUND_MOST; one = one->next ) {

		net_address read;

		if ( socket_address_read ( one->address, static_cast < int32_t > ( one->address_size ), read, true ) )
			out.push ( read );

	}

	FreeAddrInfoW ( found );

}

#elif defined ( __linux__ )

void os::naming_look ( const stock::text& name, stock::list < net_address >& out ) {

	stock::list < uint8_t > page;
	stock::list < net_address > servers;
	stock::list < stock::text > names;

	if ( file_load ( stock::text ( "/etc/hosts" ), page ) == file_error::NONE )
		naming_hosts ( reinterpret_cast < const char* > ( page.data ( ) ), page.count ( ), name, out );

	if ( !out.empty ( ) )
		return;

	page.clear ( );

	if ( file_load ( stock::text ( "/etc/resolv.conf" ), page ) == file_error::NONE )
		naming_servers ( reinterpret_cast < const char* > ( page.data ( ) ), page.count ( ), servers );

	naming_endings ( reinterpret_cast < const char* > ( page.data ( ) ), page.count ( ), name, names );

	for ( int32_t i = 0; i < NAMING_TRIES * servers.count ( ); i++ ) {

		const net_address& server = servers [ i % servers.count ( ) ];

		if ( !naming_ask_server ( server, names [ 0 ], NAMING_KIND_V4, out ) )
			continue;

		for ( int32_t n = 0; n < names.count ( ) && out.empty ( ); n++ ) {

			if ( n > 0 )
				naming_ask_server ( server, names [ n ], NAMING_KIND_V4, out );

			naming_ask_server ( server, names [ n ], NAMING_KIND_V6, out );

		}

		return;

	}

}

#endif