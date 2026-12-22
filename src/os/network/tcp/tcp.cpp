#include "os/network/tcp/tcp.h"
#include "os/windows/sockets/sockets.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/sockets/sockets.h"

os::socket_watch os::tcp_watch ( const tcp_socket& of, bool read, bool write ) {

	socket_watch made;

	made.handle = of.handle;
	made.read = read;
	made.write = write;

	return made;

}

os::socket_error os::tcp_connected ( tcp_socket& on ) {

	if ( on.state == tcp_state::OPEN )
		return socket_error::NONE;

	if ( on.state != tcp_state::CONNECTING )
		return socket_error::CLOSED;

	socket_watch watch = tcp_watch ( on, false, true );
	int32_t found = sockets_wait ( &watch, 1, 0 );

	if ( found == 0 )
		return socket_error::EMPTY;

	socket_error why = found < 0 ? socket_error::FAILED : tcp_trouble ( on );

	if ( why == socket_error::NONE )
		on.state = tcp_state::OPEN;
	else
		tcp_close ( on );

	return why;

}

os::socket_error os::tcp_local ( const tcp_socket& of, net_address& out ) {

	return tcp_name ( of, false, out );

}

os::socket_error os::tcp_remote ( const tcp_socket& of, net_address& out ) {

	return tcp_name ( of, true, out );

}

void os::tcp_close ( tcp_socket& of ) {

	if ( of.handle != 0 )
		tcp_drop ( of.handle );

	of = tcp_socket ( );

}

#if defined ( _WIN32 )

os::socket_error os::tcp_make ( address_family family, uint64_t& out ) {

	out = 0;

	if ( family == address_family::NONE )
		return socket_error::BAD_ADDRESS;

	if ( !sockets_start ( ) )
		return socket_error::FAILED;

	uint64_t made = WSASocketW ( family == address_family::V4 ? WIN32_AF_INET : WIN32_AF_INET6, WIN32_SOCK_STREAM, WIN32_IPPROTO_TCP, nullptr, 0, WIN32_WSA_FLAG_NO_HANDLE_INHERIT );

	if ( made == WIN32_SOCKET_INVALID )
		return socket_error_from ( WSAGetLastError ( ), true );

	uint32_t quiet = 1;
	int32_t yes = 1;

	if ( ioctlsocket ( made, static_cast < int32_t > ( WIN32_FIONBIO ), &quiet ) != 0 ) {

		closesocket ( made );

		return socket_error::FAILED;

	}

	setsockopt ( made, WIN32_IPPROTO_TCP, WIN32_TCP_NODELAY, reinterpret_cast < const char* > ( &yes ), 4 );

	if ( family == address_family::V6 )
		setsockopt ( made, WIN32_IPPROTO_IPV6, WIN32_IPV6_V6ONLY, reinterpret_cast < const char* > ( &yes ), 4 );

	out = made;

	return socket_error::NONE;

}

void os::tcp_drop ( uint64_t handle ) {

	closesocket ( handle );

}

os::socket_error os::tcp_listen ( tcp_socket& out, const net_address& at ) {

	out = tcp_socket ( );

	uint64_t made = 0;
	socket_error why = tcp_make ( at.family, made );

	if ( why != socket_error::NONE )
		return why;

	uint8_t name [ 28 ] = { };
	int32_t size = socket_address_write ( at, name, true );
	int32_t yes = 1;

	setsockopt ( made, WIN32_SOL_SOCKET, WIN32_SO_EXCLUSIVEADDRUSE, reinterpret_cast < const char* > ( &yes ), 4 );

	if ( bind ( made, name, size ) != 0 || listen ( made, TCP_WAITING_MOST ) != 0 ) {

		why = socket_error_from ( WSAGetLastError ( ), true );
		closesocket ( made );

		return why;

	}

	out.handle = made;
	out.family = at.family;
	out.state = tcp_state::LISTENING;

	return socket_error::NONE;

}

os::socket_error os::tcp_accept ( const tcp_socket& on, tcp_socket& out, net_address& from ) {

	out = tcp_socket ( );
	from = net_address ( );

	if ( on.state != tcp_state::LISTENING )
		return socket_error::CLOSED;

	for ( int32_t attempt = 0; attempt < TCP_WAITING_MOST; attempt++ ) {

		uint8_t name [ 128 ] = { };
		int32_t size = 128;
		uint64_t made = accept ( on.handle, name, &size );

		if ( made == WIN32_SOCKET_INVALID ) {

			int32_t code = WSAGetLastError ( );

			if ( code == WIN32_WSAECONNRESET || code == WIN32_WSAECONNABORTED || code == WIN32_WSAEINTR )
				continue;

			return socket_error_from ( code, true );

		}

		uint32_t quiet = 1;
		int32_t yes = 1;

		SetHandleInformation ( reinterpret_cast < void* > ( made ), WIN32_HANDLE_FLAG_INHERIT, 0 );

		if ( ioctlsocket ( made, static_cast < int32_t > ( WIN32_FIONBIO ), &quiet ) != 0 || !socket_address_read ( name, size, from, true ) ) {

			closesocket ( made );

			continue;

		}

		setsockopt ( made, WIN32_IPPROTO_TCP, WIN32_TCP_NODELAY, reinterpret_cast < const char* > ( &yes ), 4 );
		out.handle = made;
		out.family = on.family;
		out.state = tcp_state::OPEN;

		return socket_error::NONE;

	}

	return socket_error::EMPTY;

}

os::socket_error os::tcp_connect ( tcp_socket& out, const net_address& to ) {

	out = tcp_socket ( );

	uint64_t made = 0;
	socket_error why = tcp_make ( to.family, made );

	if ( why != socket_error::NONE )
		return why;

	uint8_t name [ 28 ] = { };
	int32_t size = socket_address_write ( to, name, true );
	bool open = connect ( made, name, size ) == 0;

	if ( !open ) {

		int32_t code = WSAGetLastError ( );

		if ( code != WIN32_WSAEWOULDBLOCK ) {

			closesocket ( made );

			return socket_error_from ( code, true );

		}

	}

	out.handle = made;
	out.family = to.family;
	out.state = open ? tcp_state::OPEN : tcp_state::CONNECTING;

	return socket_error::NONE;

}

os::socket_error os::tcp_trouble ( const tcp_socket& of ) {

	int32_t code = 0;
	int32_t size = 4;

	if ( getsockopt ( of.handle, WIN32_SOL_SOCKET, WIN32_SO_ERROR, reinterpret_cast < char* > ( &code ), &size ) != 0 )
		return socket_error_from ( WSAGetLastError ( ), true );

	return code == 0 ? socket_error::NONE : socket_error_from ( code, true );

}

os::socket_error os::tcp_send ( const tcp_socket& on, const void* bytes, int32_t size, int32_t& sent ) {

	sent = 0;

	if ( on.state != tcp_state::OPEN )
		return socket_error::CLOSED;

	if ( size <= 0 )
		return socket_error::NONE;

	int32_t took = send ( on.handle, static_cast < const char* > ( bytes ), size, 0 );

	if ( took >= 0 ) {

		sent = took;

		return socket_error::NONE;

	}

	socket_error why = socket_error_from ( WSAGetLastError ( ), true );

	return why == socket_error::EMPTY ? socket_error::NO_ROOM : why;

}

os::socket_error os::tcp_receive ( const tcp_socket& on, void* into, int32_t room, int32_t& got ) {

	got = 0;

	if ( on.state != tcp_state::OPEN )
		return socket_error::CLOSED;

	if ( room <= 0 )
		return socket_error::NO_ROOM;

	int32_t read = recv ( on.handle, static_cast < char* > ( into ), room, 0 );

	if ( read < 0 )
		return socket_error_from ( WSAGetLastError ( ), true );

	got = read;

	return read == 0 ? socket_error::ENDED : socket_error::NONE;

}

os::socket_error os::tcp_finish ( const tcp_socket& on ) {

	if ( on.state != tcp_state::OPEN )
		return socket_error::CLOSED;

	return shutdown ( on.handle, WIN32_SHUT_SEND ) == 0 ? socket_error::NONE : socket_error_from ( WSAGetLastError ( ), true );

}

os::socket_error os::tcp_name ( const tcp_socket& of, bool remote, net_address& out ) {

	out = net_address ( );

	if ( of.handle == 0 )
		return socket_error::CLOSED;

	uint8_t name [ 128 ] = { };
	int32_t size = 128;
	int32_t result = remote ? getpeername ( of.handle, name, &size ) : getsockname ( of.handle, name, &size );

	if ( result != 0 )
		return socket_error_from ( WSAGetLastError ( ), true );

	return socket_address_read ( name, size, out, true ) ? socket_error::NONE : socket_error::FAILED;

}

#elif defined ( __linux__ )

os::socket_error os::tcp_make ( address_family family, uint64_t& out ) {

	out = 0;

	if ( family == address_family::NONE )
		return socket_error::BAD_ADDRESS;

	int64_t made = linux_call ( LINUX_CALL_SOCKET, family == address_family::V4 ? LINUX_AF_INET : LINUX_AF_INET6, LINUX_SOCK_STREAM | LINUX_SOCK_NONBLOCK | LINUX_SOCK_CLOEXEC, LINUX_IPPROTO_TCP );

	if ( linux_failed ( made ) )
		return socket_error_from ( linux_error ( made ), false );

	int32_t yes = 1;

	linux_call ( LINUX_CALL_SETSOCKOPT, made, LINUX_IPPROTO_TCP, LINUX_TCP_NODELAY, &yes, 4 );

	if ( family == address_family::V6 )
		linux_call ( LINUX_CALL_SETSOCKOPT, made, LINUX_IPPROTO_IPV6, LINUX_IPV6_V6ONLY, &yes, 4 );

	out = static_cast < uint64_t > ( made ) + 1;

	return socket_error::NONE;

}

void os::tcp_drop ( uint64_t handle ) {

	linux_call ( LINUX_CALL_CLOSE, static_cast < int64_t > ( handle - 1 ) );

}

os::socket_error os::tcp_listen ( tcp_socket& out, const net_address& at ) {

	out = tcp_socket ( );

	uint64_t made = 0;
	socket_error why = tcp_make ( at.family, made );

	if ( why != socket_error::NONE )
		return why;

	int64_t file = static_cast < int64_t > ( made - 1 );
	uint8_t name [ 28 ] = { };
	int32_t size = socket_address_write ( at, name, false );
	int32_t yes = 1;

	linux_call ( LINUX_CALL_SETSOCKOPT, file, LINUX_SOL_SOCKET, LINUX_SO_REUSEADDR, &yes, 4 );

	int64_t result = linux_call ( LINUX_CALL_BIND, file, name, size );

	if ( !linux_failed ( result ) )
		result = linux_call ( LINUX_CALL_LISTEN, file, TCP_WAITING_MOST );

	if ( linux_failed ( result ) ) {

		tcp_drop ( made );

		return socket_error_from ( linux_error ( result ), false );

	}

	out.handle = made;
	out.family = at.family;
	out.state = tcp_state::LISTENING;

	return socket_error::NONE;

}

os::socket_error os::tcp_accept ( const tcp_socket& on, tcp_socket& out, net_address& from ) {

	out = tcp_socket ( );
	from = net_address ( );

	if ( on.state != tcp_state::LISTENING )
		return socket_error::CLOSED;

	for ( int32_t attempt = 0; attempt < TCP_WAITING_MOST; attempt++ ) {

		uint8_t name [ 128 ] = { };
		uint32_t size = 128;
		int64_t made = linux_call ( LINUX_CALL_ACCEPT4, static_cast < int64_t > ( on.handle - 1 ), name, &size, LINUX_SOCK_NONBLOCK | LINUX_SOCK_CLOEXEC );

		if ( linux_failed ( made ) ) {

			int32_t code = linux_error ( made );

			if ( code == LINUX_EINTR || code == LINUX_ECONNABORTED )
				continue;

			return socket_error_from ( code, false );

		}

		uint64_t handle = static_cast < uint64_t > ( made ) + 1;

		if ( !socket_address_read ( name, static_cast < int32_t > ( size ), from, false ) ) {

			tcp_drop ( handle );

			continue;

		}

		int32_t yes = 1;

		linux_call ( LINUX_CALL_SETSOCKOPT, made, LINUX_IPPROTO_TCP, LINUX_TCP_NODELAY, &yes, 4 );
		out.handle = handle;
		out.family = on.family;
		out.state = tcp_state::OPEN;

		return socket_error::NONE;

	}

	return socket_error::EMPTY;

}

os::socket_error os::tcp_connect ( tcp_socket& out, const net_address& to ) {

	out = tcp_socket ( );

	uint64_t made = 0;
	socket_error why = tcp_make ( to.family, made );

	if ( why != socket_error::NONE )
		return why;

	uint8_t name [ 28 ] = { };
	int32_t size = socket_address_write ( to, name, false );
	int64_t result = linux_call ( LINUX_CALL_CONNECT, static_cast < int64_t > ( made - 1 ), name, size );
	bool open = !linux_failed ( result );

	if ( !open && linux_error ( result ) != LINUX_EINPROGRESS && linux_error ( result ) != LINUX_EINTR ) {

		tcp_drop ( made );

		return socket_error_from ( linux_error ( result ), false );

	}

	out.handle = made;
	out.family = to.family;
	out.state = open ? tcp_state::OPEN : tcp_state::CONNECTING;

	return socket_error::NONE;

}

os::socket_error os::tcp_trouble ( const tcp_socket& of ) {

	int32_t code = 0;
	uint32_t size = 4;
	int64_t result = linux_call ( LINUX_CALL_GETSOCKOPT, static_cast < int64_t > ( of.handle - 1 ), LINUX_SOL_SOCKET, LINUX_SO_ERROR, &code, &size );

	if ( linux_failed ( result ) )
		return socket_error_from ( linux_error ( result ), false );

	return code == 0 ? socket_error::NONE : socket_error_from ( code, false );

}

os::socket_error os::tcp_send ( const tcp_socket& on, const void* bytes, int32_t size, int32_t& sent ) {

	sent = 0;

	if ( on.state != tcp_state::OPEN )
		return socket_error::CLOSED;

	if ( size <= 0 )
		return socket_error::NONE;

	int64_t took = -LINUX_EINTR;

	while ( took == -LINUX_EINTR )
		took = linux_call ( LINUX_CALL_SENDTO, static_cast < int64_t > ( on.handle - 1 ), bytes, size, LINUX_MSG_DONTWAIT | LINUX_MSG_NOSIGNAL, nullptr, 0 );

	if ( !linux_failed ( took ) ) {

		sent = static_cast < int32_t > ( took );

		return socket_error::NONE;

	}

	socket_error why = socket_error_from ( linux_error ( took ), false );

	return why == socket_error::EMPTY ? socket_error::NO_ROOM : why;

}

os::socket_error os::tcp_receive ( const tcp_socket& on, void* into, int32_t room, int32_t& got ) {

	got = 0;

	if ( on.state != tcp_state::OPEN )
		return socket_error::CLOSED;

	if ( room <= 0 )
		return socket_error::NO_ROOM;

	int64_t read = -LINUX_EINTR;

	while ( read == -LINUX_EINTR )
		read = linux_call ( LINUX_CALL_RECVFROM, static_cast < int64_t > ( on.handle - 1 ), into, room, LINUX_MSG_DONTWAIT, nullptr, nullptr );

	if ( linux_failed ( read ) )
		return socket_error_from ( linux_error ( read ), false );

	got = static_cast < int32_t > ( read );

	return read == 0 ? socket_error::ENDED : socket_error::NONE;

}

os::socket_error os::tcp_finish ( const tcp_socket& on ) {

	if ( on.state != tcp_state::OPEN )
		return socket_error::CLOSED;

	int64_t result = linux_call ( LINUX_CALL_SHUTDOWN, static_cast < int64_t > ( on.handle - 1 ), LINUX_SHUT_SEND );

	return linux_failed ( result ) ? socket_error_from ( linux_error ( result ), false ) : socket_error::NONE;

}

os::socket_error os::tcp_name ( const tcp_socket& of, bool remote, net_address& out ) {

	out = net_address ( );

	if ( of.handle == 0 )
		return socket_error::CLOSED;

	uint8_t name [ 128 ] = { };
	uint32_t size = 128;
	int64_t result = linux_call ( remote ? LINUX_CALL_GETPEERNAME : LINUX_CALL_GETSOCKNAME, static_cast < int64_t > ( of.handle - 1 ), name, &size );

	if ( linux_failed ( result ) )
		return socket_error_from ( linux_error ( result ), false );

	return socket_address_read ( name, static_cast < int32_t > ( size ), out, false ) ? socket_error::NONE : socket_error::FAILED;

}

#endif