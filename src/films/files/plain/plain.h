#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/frame/frame.h"
#include "sound/sources/supply/supply.h"

#define PLAIN_ENDING "y4m"
#define PLAIN_LINE_MOST 1024

namespace films {

	struct plain_reader {

		frame_shape shape;
		uint32_t rate = 30;
		uint32_t per = 1;
		int32_t frames = 0;
		int32_t deep = 1;
		int32_t down = 0;
		int64_t first = 0;
		int64_t each = 0;
		stock::list < uint8_t > bytes;

	};

	bool plain_is ( const uint8_t* bytes, int64_t size );

	bool plain_line ( const sound::supply& from, int64_t at, stock::text& out );

	bool plain_color ( const stock::text& word, plain_reader& to );

	bool plain_open ( plain_reader& to, const sound::supply& from, stock::text& why );

	bool plain_read ( plain_reader& of, const sound::supply& from, int32_t which, frame& out, stock::text& why );

}