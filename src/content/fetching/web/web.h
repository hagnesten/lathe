#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "os/network/tcp/tcp.h"

#define WEB_START "http://"
#define WEB_START_SEALED "https://"
#define WEB_PORT 80
#define WEB_ADDRESS_MOST 2048
#define WEB_HEAD_MOST 65536
#define WEB_LINE_MOST 32
#define WEB_MOVES_MOST 5
#define WEB_CHUNK 65536
#define WEB_CONNECT 10000000000ll
#define WEB_STUCK 20000000000ll
#define WEB_SIZE_MOST 0x4000000000000000ll

namespace content {

	enum class web_stage : int32_t {

		HEAD,
		BODY,
		CHUNK_SIZE,
		CHUNK,
		CHUNK_END,
		TAIL,
		DONE,
		BAD

	};

	enum class web_said : int32_t {

		FINE,
		STOPPED,
		AWAY,
		REFUSED,
		FULL

	};

	struct web_place {

		stock::text host;
		uint16_t port = WEB_PORT;
		stock::text path;

	};

	struct web_answer {

		web_stage stage = web_stage::HEAD;
		stock::list < char > line;
		int32_t head = 0;
		int32_t status = 0;
		bool first = true;
		bool chunked = false;
		int64_t size = -1;
		int64_t from = 0;
		int64_t left = 0;
		stock::text moved;

	};

	struct web_sink {

		void* given = nullptr;
		bool ( *start ) ( void* given, int64_t from, int64_t size ) = nullptr;
		bool ( *take ) ( void* given, const uint8_t* bytes, int32_t size ) = nullptr;

	};

	bool web_read ( const stock::text& address, web_place& out, stock::text& why );

	stock::text web_moved ( const web_place& from, const stock::text& to );

	stock::text web_join ( const stock::text& folder, const stock::text& name );

	stock::text web_ask ( const web_place& at, int64_t from );

	int32_t web_feed ( web_answer& answer, const uint8_t* bytes, int32_t size, const uint8_t*& body, int32_t& body_size );

	void web_line ( web_answer& answer );

	void web_head_end ( web_answer& answer );

	bool web_digits ( const char* letters, int32_t size, int64_t& out );

	web_said web_get ( const stock::text& address, int64_t from, const web_sink& sink, const stock::atomic < int32_t >* stop, stock::text& why );

	web_said web_get_one ( const web_place& at, int64_t from, const web_sink& sink, const stock::atomic < int32_t >* stop, stock::text& moved, stock::text& why );

}