#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_SOCKETS_VERSION 0x0202u
#define WIN32_SOCKET_INVALID 0xFFFFFFFFFFFFFFFFull
#define WIN32_SOCKET_FAILED -1
#define WIN32_AF_INET 2
#define WIN32_AF_INET6 23
#define WIN32_SOCK_STREAM 1
#define WIN32_SOCK_DGRAM 2
#define WIN32_IPPROTO_TCP 6
#define WIN32_TCP_NODELAY 1
#define WIN32_SHUT_SEND 1
#define WIN32_IPPROTO_UDP 17
#define WIN32_IPPROTO_IPV6 41
#define WIN32_IPV6_V6ONLY 27
#define WIN32_SOL_SOCKET 0xFFFF
#define WIN32_SO_EXCLUSIVEADDRUSE -5
#define WIN32_SO_SNDBUF 0x1001
#define WIN32_SO_RCVBUF 0x1002
#define WIN32_SO_ERROR 0x1007
#define WIN32_FIONBIO 0x8004667Eu
#define WIN32_SIO_UDP_CONNRESET 0x9800000Cu
#define WIN32_SIO_UDP_NETRESET 0x9800000Fu
#define WIN32_WSA_FLAG_NO_HANDLE_INHERIT 0x80u
#define WIN32_HANDLE_FLAG_INHERIT 0x1u
#define WIN32_POLLRDNORM 0x0100
#define WIN32_POLLWRNORM 0x0010
#define WIN32_POLLERR 0x0001
#define WIN32_POLLHUP 0x0002
#define WIN32_POLLNVAL 0x0004
#define WIN32_WSAEINTR 10004
#define WIN32_WSAEACCES 10013
#define WIN32_WSAEINVAL 10022
#define WIN32_WSAEWOULDBLOCK 10035
#define WIN32_WSAEMSGSIZE 10040
#define WIN32_WSAEAFNOSUPPORT 10047
#define WIN32_WSAEADDRINUSE 10048
#define WIN32_WSAEADDRNOTAVAIL 10049
#define WIN32_WSAENETUNREACH 10051
#define WIN32_WSAENETRESET 10052
#define WIN32_WSAECONNABORTED 10053
#define WIN32_WSAECONNRESET 10054
#define WIN32_WSAENOBUFS 10055
#define WIN32_WSAEHOSTUNREACH 10065

namespace os {

	struct win32_sockets_data {

		uint16_t version;
		uint16_t high_version;
		uint16_t sockets_most;
		uint16_t datagram_most;
		char* vendor;
		char description [ 257 ];
		char status [ 129 ];
		uint8_t spare [ 64 ];

	};

	struct win32_name_answer {

		int32_t flags;
		int32_t family;
		int32_t kind;
		int32_t protocol;
		uint64_t address_size;
		wchar_t* canonical;
		const uint8_t* address;
		win32_name_answer* next;

	};

	struct win32_socket_poll {

		uint64_t socket = 0;
		int16_t wanted = 0;
		int16_t happened = 0;

	};

}

extern "C" {

	__declspec ( dllimport ) int32_t __stdcall WSAStartup ( uint16_t version, os::win32_sockets_data* data );

	__declspec ( dllimport ) int32_t __stdcall WSAGetLastError ( );

	__declspec ( dllimport ) uint64_t __stdcall WSASocketW ( int32_t family, int32_t type, int32_t protocol, void* info, uint32_t group, uint32_t flags );

	__declspec ( dllimport ) int32_t __stdcall closesocket ( uint64_t socket );

	__declspec ( dllimport ) int32_t __stdcall bind ( uint64_t socket, const void* name, int32_t size );

	__declspec ( dllimport ) int32_t __stdcall listen ( uint64_t socket, int32_t waiting );

	__declspec ( dllimport ) uint64_t __stdcall accept ( uint64_t socket, void* name, int32_t* size );

	__declspec ( dllimport ) int32_t __stdcall connect ( uint64_t socket, const void* name, int32_t size );

	__declspec ( dllimport ) int32_t __stdcall shutdown ( uint64_t socket, int32_t how );

	__declspec ( dllimport ) int32_t __stdcall send ( uint64_t socket, const char* bytes, int32_t size, int32_t flags );

	__declspec ( dllimport ) int32_t __stdcall recv ( uint64_t socket, char* bytes, int32_t size, int32_t flags );

	__declspec ( dllimport ) int32_t __stdcall sendto ( uint64_t socket, const char* bytes, int32_t size, int32_t flags, const void* to, int32_t to_size );

	__declspec ( dllimport ) int32_t __stdcall recvfrom ( uint64_t socket, char* bytes, int32_t size, int32_t flags, void* from, int32_t* from_size );

	__declspec ( dllimport ) int32_t __stdcall getsockname ( uint64_t socket, void* name, int32_t* size );

	__declspec ( dllimport ) int32_t __stdcall getpeername ( uint64_t socket, void* name, int32_t* size );

	__declspec ( dllimport ) int32_t __stdcall getsockopt ( uint64_t socket, int32_t level, int32_t name, char* value, int32_t* size );

	__declspec ( dllimport ) int32_t __stdcall setsockopt ( uint64_t socket, int32_t level, int32_t name, const char* value, int32_t size );

	__declspec ( dllimport ) int32_t __stdcall ioctlsocket ( uint64_t socket, int32_t command, uint32_t* value );

	__declspec ( dllimport ) int32_t __stdcall WSAIoctl ( uint64_t socket, uint32_t code, void* given, uint32_t given_size, void* back, uint32_t back_size, uint32_t* returned, void* overlapped, void* routine );

	__declspec ( dllimport ) int32_t __stdcall GetAddrInfoW ( const wchar_t* name, const wchar_t* service, const os::win32_name_answer* wish, os::win32_name_answer** out );

	__declspec ( dllimport ) void __stdcall FreeAddrInfoW ( os::win32_name_answer* of );

	__declspec ( dllimport ) int32_t __stdcall WSAPoll ( os::win32_socket_poll* sockets, uint32_t count, int32_t milliseconds );

}

#endif