#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "net/web/errands/errands.h"

#define WEB_START "http://"
#define WEB_CHUNK 65536
#define WEB_CONNECT 10000000000ll
#define WEB_STUCK 20000000000ll
#define WEB_LOOK 100000000ll
#define WEB_SIZE_MOST 0x4000000000000000ll

namespace content {

	enum class web_said : int32_t {

		FINE,
		STOPPED,
		AWAY,
		REFUSED,
		FULL

	};

	struct web_sink {

		void* given = nullptr;
		bool ( *start ) ( void* given, int64_t from, int64_t size ) = nullptr;
		bool ( *take ) ( void* given, const uint8_t* bytes, int32_t size ) = nullptr;

	};

	bool web_is ( const stock::text& address );

	bool web_read ( const stock::text& address, net::place& out, stock::text& why );

	stock::text web_join ( const stock::text& folder, const stock::text& name );

	web_said web_get ( const stock::text& address, int64_t from, const web_sink& sink, const stock::atomic < int32_t >* stop, stock::text& why );

	bool web_connect ( const net::place& to, net::errand_line& line, const stock::atomic < int32_t >* stop );

	web_said web_get_one ( const net::place& to, net::errand_line& line, net::exchange& got, int64_t from, const web_sink& sink, const stock::atomic < int32_t >* stop, stock::text& why );

	bool web_begin ( const net::exchange& got, const web_sink& sink );

}