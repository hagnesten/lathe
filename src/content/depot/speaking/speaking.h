#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "content/cooking/cache/cache.h"
#include "os/network/addresses/addresses.h"

#define SPEAKING_START "lathe://"
#define SPEAKING_PORT 47815
#define SPEAKING_MARK 0x5450444Cu
#define SPEAKING_VERSION 1
#define SPEAKING_HEAD 32
#define SPEAKING_NONCE 32
#define SPEAKING_PROOF 32
#define SPEAKING_KEY 32
#define SPEAKING_FIGURES 40
#define SPEAKING_BODY_MOST 0x10000000ll
#define SPEAKING_WORD_VARIABLE "LATHE_CACHE_WORD"
#define SPEAKING_WORD_FILE ".lathe/cache-word"
#define SPEAKING_WORD_MOST 256

namespace content {

	enum class speaking_kind : uint8_t {

		HELLO,
		PROVE,
		TAKE,
		PUT,
		FIGURES,
		COUNT

	};

	enum class speaking_state : uint8_t {

		ASKING,
		FINE,
		MISSING,
		LOCKED,
		REFUSED,
		FULL,
		COUNT

	};

	struct speaking_head {

		speaking_kind kind = speaking_kind::HELLO;
		speaking_state state = speaking_state::ASKING;
		cache_key key;
		int64_t size = 0;

	};

	struct speaking_figures {

		int64_t files = 0;
		int64_t bytes = 0;
		int64_t room = 0;
		int64_t given = 0;
		int64_t taken = 0;

	};

	void speaking_write ( const speaking_head& head, uint8_t* out );

	bool speaking_read ( const uint8_t* bytes, speaking_head& out );

	void speaking_figures_write ( const speaking_figures& from, uint8_t* out );

	void speaking_figures_read ( const uint8_t* bytes, speaking_figures& out );

	bool speaking_is ( const stock::text& place );

	stock::text speaking_shown ( const stock::text& place );

	bool speaking_address ( const stock::text& place, os::net_address& out, stock::text& name, stock::text& why );

	void speaking_key ( const stock::text& word, uint8_t* out );

	void speaking_prove ( const uint8_t* key, const uint8_t* servers, const uint8_t* clients, uint8_t* out );

	stock::text speaking_word ( const stock::text& root );

	bool speaking_word_keep ( const stock::text& root, const stock::text& word, stock::text& why );

}