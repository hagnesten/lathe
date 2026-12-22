#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "os/network/tcp/tcp.h"

#define STEADY_LOOK 200000000ll

namespace os {

	socket_error steady_connect ( tcp_socket& on, const net_address& to, int64_t patience, const stock::atomic < int32_t >* stop = nullptr );

	socket_error steady_send ( const tcp_socket& on, const void* bytes, int32_t size, int64_t patience, const stock::atomic < int32_t >* stop = nullptr );

	socket_error steady_receive ( const tcp_socket& on, void* into, int32_t room, int32_t& got, int64_t patience, const stock::atomic < int32_t >* stop = nullptr );

	socket_error steady_receive_all ( const tcp_socket& on, void* into, int32_t size, int64_t patience, const stock::atomic < int32_t >* stop = nullptr );

	socket_error steady_wait ( const tcp_socket& on, bool read, int64_t deadline, const stock::atomic < int32_t >* stop );

}