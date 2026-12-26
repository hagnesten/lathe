#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/kernel/kernel.h"

#if defined ( __linux__ )

#if !defined ( __aarch64__ )

#define LINUX_CALL_SHUTDOWN 48
#define LINUX_CALL_GETSOCKNAME 51
#define LINUX_CALL_GETPEERNAME 52
#define LINUX_CALL_SETSOCKOPT 54
#define LINUX_CALL_GETSOCKOPT 55

#endif

#define LINUX_AF_INET 2
#define LINUX_AF_INET6 10
#define LINUX_IPPROTO_TCP 6
#define LINUX_IPPROTO_UDP 17
#define LINUX_IPPROTO_IPV6 41
#define LINUX_IPV6_V6ONLY 26
#define LINUX_TCP_NODELAY 1
#define LINUX_SHUT_SEND 1
#define LINUX_SO_REUSEADDR 2
#define LINUX_SO_ERROR 4
#define LINUX_SO_SNDBUF 7
#define LINUX_SO_RCVBUF 8
#define LINUX_MSG_TRUNC 0x20
#define LINUX_POLL_INVALID 0x020
#define LINUX_EMSGSIZE 90
#define LINUX_EAFNOSUPPORT 97
#define LINUX_EADDRNOTAVAIL 99
#define LINUX_ENETUNREACH 101
#define LINUX_ECONNABORTED 103
#define LINUX_ENOBUFS 105
#define LINUX_ECONNREFUSED 111
#define LINUX_EHOSTUNREACH 113
#define LINUX_EINPROGRESS 115

#endif