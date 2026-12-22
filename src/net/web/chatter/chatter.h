#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define CHATTER_KEY_BYTES 16
#define CHATTER_CONTROL_MOST 125

namespace net {

	enum class chatter_kind : uint8_t {

		MORE = 0,
		WORDS = 1,
		BYTES = 2,
		CLOSE = 8,
		PING = 9,
		PONG = 10

	};

	enum class chatter_fault : uint16_t {

		NORMAL = 1000,
		PROTOCOL = 1002,
		LETTERS = 1007,
		TOO_LARGE = 1009

	};

	struct web_message {

		bool words = false;
		stock::list < uint8_t > bytes;

	};

	struct chatter {

		int64_t most = 0;
		int64_t kept = 0;
		bool serving = false;
		stock::list < uint8_t > received;
		web_message building;
		bool inside = false;
		stock::list < web_message > messages;
		stock::list < uint8_t > replies;
		bool ended = false;
		stock::text problem;

	};

	stock::text chatter_answer ( const stock::text& key );

	void chatter_frame ( chatter_kind kind, const uint8_t* bytes, int32_t size, const uint8_t* mask, stock::list < uint8_t >& out );

	void chatter_say ( chatter_kind kind, const uint8_t* bytes, int32_t size, stock::list < uint8_t >& out );

	void chatter_reply ( chatter& of, chatter_kind kind, const uint8_t* bytes, int32_t size );

	void chatter_close ( chatter& of, chatter_fault why, const char* problem );

	void chatter_feed ( chatter& of, const uint8_t* bytes, int32_t size );

	int32_t chatter_next ( chatter& of );

	bool chatter_take ( chatter& of, chatter_kind kind, bool last, const uint8_t* bytes, int32_t size );

	bool chatter_control ( chatter& of, chatter_kind kind, const uint8_t* bytes, int32_t size );

}