#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/network/tcp/tcp.h"
#include "net/web/chatter/chatter.h"

#define VISITS_MOST 8
#define VISITS_HEAD_MOST 8192
#define VISITS_MESSAGE_MOST 1024
#define VISITS_MESSAGES_MOST 256
#define VISITS_WAITING_MOST 16777216
#define VISITS_PATIENCE 5000000000ll
#define VISITS_KEY_BYTES 16
#define VISITS_SOCKET_PATH "/play"

namespace net {

	enum class visit_step : uint8_t {

		HEAD,
		KNOCKING,
		WELCOME,
		LEAVING

	};

	struct visit {

		os::tcp_socket link;
		visit_step step = visit_step::HEAD;
		int64_t since = 0;
		stock::list < uint8_t > got;
		stock::list < uint8_t > sending;
		int32_t sent = 0;
		chatter talk;
		bool told = false;
		bool film = false;
		bool follows = false;
		uint32_t shown = 0;
		uint32_t seen = 0;

	};

	struct visit_desk {

		os::tcp_socket door;
		stock::text key;
		stock::text page;
		stock::list < visit* > visits;

		visit_desk ( ) = default;

		visit_desk ( const visit_desk& ) = delete;

		visit_desk& operator = ( const visit_desk& ) = delete;

		~visit_desk ( );

	};

	bool visits_open ( visit_desk& of, const os::net_address& at, const stock::text& page, stock::text& why );

	void visits_close ( visit_desk& of );

	void visits_update ( visit_desk& of, int64_t now );

	bool visits_turn ( const visit_desk& of, visit& one, int64_t now );

	void visits_read ( const visit_desk& of, visit& one );

	void visits_head ( const visit_desk& of, visit& one );

	stock::text visits_field ( const stock::text& head, const char* name );

	void visits_answer ( visit& one, const char* status, const char* kind, const stock::text& body );

	void visits_knock ( const visit_desk& of, visit& one );

	void visits_say ( visit& one, chatter_kind kind, const uint8_t* bytes, int32_t size );

	void visits_words ( visit& one, const char* words );

	void visits_flush ( visit& one );

}