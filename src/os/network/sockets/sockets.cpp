#include "os/network/sockets/sockets.h"
#include "os/windows/sockets/sockets.h"
#include "os/linux/sockets/sockets.h"
#include "os/time/clock/clock.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/endian/endian.h"

constinit os::sockets_state os::sockets_now;

int32_t os::socket_address_write ( const net_address& from, uint8_t* out, bool windows ) {

	if ( from.family == address_family::V4 ) {

		stock::bytes_zero ( out, 16 );
		stock::write_le16 ( out, 2 );
		stock::write_be16 ( out + 2, from.port );
		stock::bytes_copy ( out + 4, from.bytes, 4 );

		return 16;

	}

	stock::bytes_zero ( out, 28 );
	stock::write_le16 ( out, windows ? 23 : 10 );
	stock::write_be16 ( out + 2, from.port );
	stock::bytes_copy ( out + 8, from.bytes, 16 );
	stock::write_le32 ( out + 24, from.scope );

	return 28;

}

bool os::socket_address_read ( const uint8_t* from, int32_t size, net_address& out, bool windows ) {

	out = net_address ( );

	if ( size < 2 )
		return false;

	uint16_t family = stock::read_le16 ( from );

	if ( family == 2 && size >= 8 ) {

		out.family = address_family::V4;
		out.port = stock::read_be16 ( from + 2 );
		stock::bytes_copy ( out.bytes, from + 4, 4 );

		return true;

	}

	if ( family == ( windows ? 23 : 10 ) && size >= 28 ) {

		out.family = address_family::V6;
		out.port = stock::read_be16 ( from + 2 );
		stock::bytes_copy ( out.bytes, from + 8, 16 );
		out.scope = stock::read_le32 ( from + 24 );

		return true;

	}

	return false;

}

bool os::udp_is_open ( const udp_socket& of ) {

	return of.handle != 0;

}

const char* os::socket_error_name ( socket_error error ) {

	switch ( error ) {

		case socket_error::NONE: return "none";
		case socket_error::EMPTY: return "nothing waiting";
		case socket_error::TOO_BIG: return "datagram too big";
		case socket_error::IN_USE: return "address in use";
		case socket_error::NOT_ALLOWED: return "not allowed";
		case socket_error::UNREACHABLE: return "unreachable";
		case socket_error::BAD_ADDRESS: return "bad address";
		case socket_error::NO_ROOM: return "no buffer room";
		case socket_error::CLOSED: return "socket closed";
			case socket_error::REFUSED: return "connection refused";
			case socket_error::RESET: return "connection broken";
			case socket_error::ENDED: return "ended by the other side";
			case socket_error::TIMED_OUT: return "timed out";
		case socket_error::FAILED: return "failed";

	}

	return "failed";

}

os::socket_error os::socket_error_from ( int32_t code, bool windows ) {

	if ( windows ) {

		switch ( code ) {

			case 10035: return socket_error::EMPTY;
			case 10040: return socket_error::TOO_BIG;
			case 10048: return socket_error::IN_USE;
			case 10013: return socket_error::NOT_ALLOWED;
			case 10022: return socket_error::BAD_ADDRESS;
			case 10047: return socket_error::BAD_ADDRESS;
			case 10049: return socket_error::BAD_ADDRESS;
			case 10051: return socket_error::UNREACHABLE;
			case 10065: return socket_error::UNREACHABLE;
			case 10055: return socket_error::NO_ROOM;
			case 10024: return socket_error::NO_ROOM;
			case 10052: return socket_error::RESET;
			case 10053: return socket_error::RESET;
			case 10054: return socket_error::RESET;
			case 10058: return socket_error::CLOSED;
			case 10060: return socket_error::TIMED_OUT;
			case 10061: return socket_error::REFUSED;
			default: return socket_error::FAILED;

		}

	}

	switch ( code ) {

		case 11: return socket_error::EMPTY;
		case 90: return socket_error::TOO_BIG;
		case 98: return socket_error::IN_USE;
		case 1: return socket_error::NOT_ALLOWED;
		case 13: return socket_error::NOT_ALLOWED;
		case 22: return socket_error::BAD_ADDRESS;
		case 97: return socket_error::BAD_ADDRESS;
		case 99: return socket_error::BAD_ADDRESS;
		case 101: return socket_error::UNREACHABLE;
		case 113: return socket_error::UNREACHABLE;
		case 12: return socket_error::NO_ROOM;
		case 105: return socket_error::NO_ROOM;
		case 23: return socket_error::NO_ROOM;
		case 24: return socket_error::NO_ROOM;
		case 32: return socket_error::RESET;
		case 103: return socket_error::RESET;
		case 104: return socket_error::RESET;
		case 110: return socket_error::TIMED_OUT;
		case 111: return socket_error::REFUSED;
		default: return socket_error::FAILED;

	}

}

os::socket_watch os::udp_watch ( const udp_socket& of ) {

	socket_watch made;

	made.handle = of.handle;
	made.read = true;

	return made;

}

int32_t os::udp_wait ( udp_socket* const* sockets, int32_t count, int64_t nanoseconds, bool* ready ) {

	if ( count < 0 || count > SOCKETS_WAIT_MOST )
		return -1;

	socket_watch list [ SOCKETS_WAIT_MOST ];

	for ( int32_t i = 0; i < count; i++ )
		list [ i ] = sockets [ i ] ? udp_watch ( *sockets [ i ] ) : socket_watch ( );

	int32_t found = sockets_wait ( list, count, nanoseconds );

	for ( int32_t i = 0; i < count; i++ )
		ready [ i ] = list [ i ].can_read;

	return found;

}

#if defined ( _WIN32 )

bool os::sockets_start ( ) {

	int32_t expected = SOCKETS_UNSTARTED;

	if ( sockets_now.started.swap_if ( expected, SOCKETS_STARTING ) ) {

		win32_sockets_data data = { };

		sockets_now.started.store ( WSAStartup ( WIN32_SOCKETS_VERSION, &data ) == 0 ? SOCKETS_READY : SOCKETS_BROKEN );

	}

	while ( sockets_now.started.load ( ) == SOCKETS_STARTING )
		stock::cpu_rest ( );

	return sockets_now.started.load ( ) == SOCKETS_READY;

}

os::socket_error os::udp_open ( udp_socket& out, const net_address& at ) {

	out = udp_socket ( );

	if ( at.family == address_family::NONE )
		return socket_error::BAD_ADDRESS;

	if ( !sockets_start ( ) )
		return socket_error::FAILED;

	uint64_t made = WSASocketW ( at.family == address_family::V4 ? WIN32_AF_INET : WIN32_AF_INET6, WIN32_SOCK_DGRAM, WIN32_IPPROTO_UDP, nullptr, 0, WIN32_WSA_FLAG_NO_HANDLE_INHERIT );

	if ( made == WIN32_SOCKET_INVALID )
		return socket_error_from ( WSAGetLastError ( ), true );

	uint32_t quiet = 1;
	int32_t no = 0;
	uint32_t returned = 0;
	int32_t room = SOCKETS_BUFFER_BYTES;
	int32_t only = 1;

	ioctlsocket ( made, static_cast < int32_t > ( WIN32_FIONBIO ), &quiet );
	WSAIoctl ( made, WIN32_SIO_UDP_CONNRESET, &no, 4, nullptr, 0, &returned, nullptr, nullptr );
	WSAIoctl ( made, WIN32_SIO_UDP_NETRESET, &no, 4, nullptr, 0, &returned, nullptr, nullptr );
	setsockopt ( made, WIN32_SOL_SOCKET, WIN32_SO_RCVBUF, reinterpret_cast < const char* > ( &room ), 4 );
	setsockopt ( made, WIN32_SOL_SOCKET, WIN32_SO_SNDBUF, reinterpret_cast < const char* > ( &room ), 4 );

	if ( at.family == address_family::V6 )
		setsockopt ( made, WIN32_IPPROTO_IPV6, WIN32_IPV6_V6ONLY, reinterpret_cast < const char* > ( &only ), 4 );

	uint8_t name [ 28 ] = { };
	int32_t size = socket_address_write ( at, name, true );

	if ( bind ( made, name, size ) != 0 ) {

		socket_error why = socket_error_from ( WSAGetLastError ( ), true );

		closesocket ( made );

		return why == socket_error::FAILED || why == socket_error::EMPTY ? socket_error::FAILED : why;

	}

	out.handle = made;
	out.family = at.family;

	return socket_error::NONE;

}

os::socket_error os::udp_send ( udp_socket& on, const net_address& to, const void* bytes, int32_t size ) {

	if ( !udp_is_open ( on ) )
		return socket_error::CLOSED;

	if ( size < 0 || size > SOCKETS_DATAGRAM_MOST )
		return socket_error::TOO_BIG;

	if ( to.family != on.family )
		return socket_error::BAD_ADDRESS;

	uint8_t name [ 28 ] = { };
	int32_t name_size = socket_address_write ( to, name, true );
	int32_t sent = sendto ( on.handle, static_cast < const char* > ( bytes ), size, 0, name, name_size );

	if ( sent == size )
		return socket_error::NONE;

	if ( sent >= 0 )
		return socket_error::FAILED;

	socket_error why = socket_error_from ( WSAGetLastError ( ), true );

	return why == socket_error::EMPTY ? socket_error::NO_ROOM : why;

}

os::socket_error os::udp_receive ( udp_socket& on, void* into, int32_t room, int32_t& got, net_address& from ) {

	got = 0;

	if ( !udp_is_open ( on ) )
		return socket_error::CLOSED;

	for ( int32_t attempt = 0; attempt < SOCKETS_WAIT_MOST; attempt++ ) {

		uint8_t name [ 128 ] = { };
		int32_t name_size = 128;
		int32_t read = recvfrom ( on.handle, static_cast < char* > ( into ), room, 0, name, &name_size );

		if ( read >= 0 ) {

			if ( !socket_address_read ( name, name_size, from, true ) )
				continue;

			got = read;

			return socket_error::NONE;

		}

		int32_t code = WSAGetLastError ( );

		if ( code == WIN32_WSAECONNRESET || code == WIN32_WSAENETRESET || code == WIN32_WSAEINTR )
			continue;

		return socket_error_from ( code, true );

	}

	return socket_error::EMPTY;

}

int32_t os::sockets_wait ( socket_watch* list, int32_t count, int64_t nanoseconds ) {

	if ( count < 0 || count > SOCKETS_WAIT_MOST )
		return -1;

	win32_socket_poll polls [ SOCKETS_WAIT_MOST ] = { };
	int32_t open = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		bool watched = list [ i ].handle != 0 && ( list [ i ].read || list [ i ].write );

		list [ i ].can_read = false;
		list [ i ].can_write = false;
		polls [ i ].socket = watched ? list [ i ].handle : WIN32_SOCKET_INVALID;
		polls [ i ].wanted = static_cast < int16_t > ( ( list [ i ].read ? WIN32_POLLRDNORM : 0 ) | ( list [ i ].write ? WIN32_POLLWRNORM : 0 ) );
		open += watched ? 1 : 0;

	}

	if ( open == 0 ) {

		if ( nanoseconds > 0 )
			clock_rest ( nanoseconds );

		return 0;

	}

	int64_t milliseconds = nanoseconds < 0 ? -1 : ( nanoseconds + 999999 ) / 1000000;

	if ( milliseconds > 0x7FFFFFFF )
		milliseconds = 0x7FFFFFFF;

	if ( WSAPoll ( polls, static_cast < uint32_t > ( count ), static_cast < int32_t > ( milliseconds ) ) < 0 )
		return -1;

	int32_t found = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( polls [ i ].socket == WIN32_SOCKET_INVALID )
			continue;

		bool over = ( polls [ i ].happened & ( WIN32_POLLERR | WIN32_POLLHUP ) ) != 0;

		list [ i ].can_read = list [ i ].read && ( over || ( polls [ i ].happened & WIN32_POLLRDNORM ) != 0 );
		list [ i ].can_write = list [ i ].write && ( over || ( polls [ i ].happened & WIN32_POLLWRNORM ) != 0 );
		found += list [ i ].can_read || list [ i ].can_write ? 1 : 0;

	}

	return found;

}

os::socket_error os::udp_local ( const udp_socket& of, net_address& out ) {

	out = net_address ( );

	if ( !udp_is_open ( of ) )
		return socket_error::CLOSED;

	uint8_t name [ 128 ] = { };
	int32_t size = 128;

	if ( getsockname ( of.handle, name, &size ) != 0 )
		return socket_error_from ( WSAGetLastError ( ), true );

	return socket_address_read ( name, size, out, true ) ? socket_error::NONE : socket_error::FAILED;

}

void os::udp_close ( udp_socket& of ) {

	if ( udp_is_open ( of ) )
		closesocket ( of.handle );

	of = udp_socket ( );

}

#elif defined ( __linux__ )

bool os::sockets_start ( ) {

	sockets_now.started.store ( SOCKETS_READY );

	return true;

}

os::socket_error os::udp_open ( udp_socket& out, const net_address& at ) {

	out = udp_socket ( );

	if ( at.family == address_family::NONE )
		return socket_error::BAD_ADDRESS;

	int64_t made = linux_call ( LINUX_CALL_SOCKET, at.family == address_family::V4 ? LINUX_AF_INET : LINUX_AF_INET6, LINUX_SOCK_DGRAM | LINUX_SOCK_NONBLOCK | LINUX_SOCK_CLOEXEC, LINUX_IPPROTO_UDP );

	if ( linux_failed ( made ) )
		return socket_error_from ( linux_error ( made ), false );

	int32_t room = SOCKETS_BUFFER_BYTES;
	int32_t only = 1;

	linux_call ( LINUX_CALL_SETSOCKOPT, made, LINUX_SOL_SOCKET, LINUX_SO_RCVBUF, &room, 4 );
	linux_call ( LINUX_CALL_SETSOCKOPT, made, LINUX_SOL_SOCKET, LINUX_SO_SNDBUF, &room, 4 );

	if ( at.family == address_family::V6 )
		linux_call ( LINUX_CALL_SETSOCKOPT, made, LINUX_IPPROTO_IPV6, LINUX_IPV6_V6ONLY, &only, 4 );

	uint8_t name [ 28 ] = { };
	int32_t size = socket_address_write ( at, name, false );
	int64_t bound = linux_call ( LINUX_CALL_BIND, made, name, size );

	if ( linux_failed ( bound ) ) {

		socket_error why = socket_error_from ( linux_error ( bound ), false );

		linux_call ( LINUX_CALL_CLOSE, made );

		return why == socket_error::EMPTY ? socket_error::FAILED : why;

	}

	out.handle = static_cast < uint64_t > ( made ) + 1;
	out.family = at.family;

	return socket_error::NONE;

}

os::socket_error os::udp_send ( udp_socket& on, const net_address& to, const void* bytes, int32_t size ) {

	if ( !udp_is_open ( on ) )
		return socket_error::CLOSED;

	if ( size < 0 || size > SOCKETS_DATAGRAM_MOST )
		return socket_error::TOO_BIG;

	if ( to.family != on.family )
		return socket_error::BAD_ADDRESS;

	uint8_t name [ 28 ] = { };
	int32_t name_size = socket_address_write ( to, name, false );
	int64_t sent = linux_call ( LINUX_CALL_SENDTO, static_cast < int64_t > ( on.handle - 1 ), bytes, size, LINUX_MSG_DONTWAIT | LINUX_MSG_NOSIGNAL, name, name_size );

	while ( sent == -LINUX_EINTR )
		sent = linux_call ( LINUX_CALL_SENDTO, static_cast < int64_t > ( on.handle - 1 ), bytes, size, LINUX_MSG_DONTWAIT | LINUX_MSG_NOSIGNAL, name, name_size );

	if ( sent == size )
		return socket_error::NONE;

	if ( !linux_failed ( sent ) )
		return socket_error::FAILED;

	socket_error why = socket_error_from ( linux_error ( sent ), false );

	return why == socket_error::EMPTY ? socket_error::NO_ROOM : why;

}

os::socket_error os::udp_receive ( udp_socket& on, void* into, int32_t room, int32_t& got, net_address& from ) {

	got = 0;

	if ( !udp_is_open ( on ) )
		return socket_error::CLOSED;

	for ( int32_t attempt = 0; attempt < SOCKETS_WAIT_MOST; attempt++ ) {

		uint8_t name [ 128 ] = { };
		uint32_t name_size = 128;
		int64_t read = linux_call ( LINUX_CALL_RECVFROM, static_cast < int64_t > ( on.handle - 1 ), into, room, LINUX_MSG_DONTWAIT | LINUX_MSG_TRUNC, name, &name_size );

		if ( !linux_failed ( read ) ) {

			if ( read > room )
				return socket_error::TOO_BIG;

			if ( !socket_address_read ( name, static_cast < int32_t > ( name_size ), from, false ) )
				continue;

			got = static_cast < int32_t > ( read );

			return socket_error::NONE;

		}

		int32_t code = linux_error ( read );

		if ( code == LINUX_EINTR || code == LINUX_ECONNREFUSED )
			continue;

		return socket_error_from ( code, false );

	}

	return socket_error::EMPTY;

}

int32_t os::sockets_wait ( socket_watch* list, int32_t count, int64_t nanoseconds ) {

	if ( count < 0 || count > SOCKETS_WAIT_MOST )
		return -1;

	linux_poll polls [ SOCKETS_WAIT_MOST ];
	int64_t deadline = nanoseconds < 0 ? -1 : clock_now ( ) + nanoseconds;

	for ( int32_t i = 0; i < count; i++ ) {

		bool watched = list [ i ].handle != 0 && ( list [ i ].read || list [ i ].write );

		list [ i ].can_read = false;
		list [ i ].can_write = false;
		polls [ i ].file = watched ? static_cast < int32_t > ( list [ i ].handle - 1 ) : -1;
		polls [ i ].wanted = static_cast < int16_t > ( ( list [ i ].read ? LINUX_POLL_IN : 0 ) | ( list [ i ].write ? LINUX_POLL_OUT : 0 ) );
		polls [ i ].happened = 0;

	}

	for ( ;; ) {

		linux_time left;

		if ( deadline >= 0 ) {

			int64_t remaining = deadline - clock_now ( );

			left = linux_span ( remaining > 0 ? remaining : 0 );

		}

		int64_t result = linux_call ( LINUX_CALL_PPOLL, polls, count, deadline >= 0 ? &left : nullptr, nullptr, 8 );

		if ( result == -LINUX_EINTR )
			continue;

		if ( linux_failed ( result ) )
			return -1;

		break;

	}

	int32_t found = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( polls [ i ].file < 0 )
			continue;

		bool over = ( polls [ i ].happened & ( LINUX_POLL_ERROR | LINUX_POLL_HANG_UP ) ) != 0;

		list [ i ].can_read = list [ i ].read && ( over || ( polls [ i ].happened & LINUX_POLL_IN ) != 0 );
		list [ i ].can_write = list [ i ].write && ( over || ( polls [ i ].happened & LINUX_POLL_OUT ) != 0 );
		found += list [ i ].can_read || list [ i ].can_write ? 1 : 0;

	}

	return found;

}

os::socket_error os::udp_local ( const udp_socket& of, net_address& out ) {

	out = net_address ( );

	if ( !udp_is_open ( of ) )
		return socket_error::CLOSED;

	uint8_t name [ 128 ] = { };
	uint32_t size = 128;
	int64_t result = linux_call ( LINUX_CALL_GETSOCKNAME, static_cast < int64_t > ( of.handle - 1 ), name, &size );

	if ( linux_failed ( result ) )
		return socket_error_from ( linux_error ( result ), false );

	return socket_address_read ( name, static_cast < int32_t > ( size ), out, false ) ? socket_error::NONE : socket_error::FAILED;

}

void os::udp_close ( udp_socket& of ) {

	if ( udp_is_open ( of ) )
		linux_call ( LINUX_CALL_CLOSE, static_cast < int64_t > ( of.handle - 1 ) );

	of = udp_socket ( );

}

#endif