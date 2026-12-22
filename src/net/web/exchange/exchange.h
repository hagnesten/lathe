#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "net/web/places/places.h"

#define EXCHANGE_HEAD_MOST 65536
#define EXCHANGE_FIELDS_MOST 128
#define EXCHANGE_CHUNK_LINE_MOST 1024

namespace net {

	enum class exchange_step : uint8_t {

		HEAD,
		COUNTED,
		CHUNK_SIZE,
		CHUNK,
		CHUNK_END,
		TRAILER,
		OPEN,
		DONE,
		FAILED

	};

	struct web_field {

		stock::text name;
		stock::text value;

	};

	struct exchange_wish {

		stock::text method = stock::text ( "GET" );
		stock::list < web_field > fields;
		stock::list < uint8_t > body;

	};

	struct exchange {

		exchange_step step = exchange_step::HEAD;
		bool bare = false;
		int64_t most = 0;
		int64_t left = 0;
		int32_t status = 0;
		int32_t head_bytes = 0;
		stock::list < char > line;
		stock::list < web_field > fields;
		stock::list < uint8_t > body;
		stock::text problem;

	};

	bool exchange_word ( const stock::text& of );

	const char* exchange_fields ( const char* lines, stock::list < web_field >& out );

	void exchange_write ( const place& to, const exchange_wish& wish, const stock::text& socket_key, stock::list < uint8_t >& out );

	const stock::text* exchange_field ( const exchange& of, const char* name );

	void exchange_done ( exchange& of );

	bool exchange_fail ( exchange& of, const char* why );

	int32_t exchange_feed ( exchange& of, const uint8_t* bytes, int32_t size );

	bool exchange_line ( exchange& of );

	bool exchange_head_line ( exchange& of, const stock::text& line );

	bool exchange_begin_body ( exchange& of );

	bool exchange_number ( const stock::text& from, uint32_t base, int64_t& out );

	void exchange_end ( exchange& of, bool goodbye );

}