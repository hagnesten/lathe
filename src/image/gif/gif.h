#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/aseprite/reading/reading.h"

#define GIF_HEAD 13
#define GIF_CODES 4096
#define GIF_CODE_BITS_MOST 12
#define GIF_DELAY_LEAST 2
#define GIF_DELAY_USUAL 10
#define GIF_KEEP 1
#define GIF_CLEAR 2
#define GIF_RESTORE 3

namespace image {

	struct gif_control {

		int32_t delay = 0;
		int32_t dispose = 0;
		int32_t transparent = -1;

	};

	struct gif_frame {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		bool interlaced = false;
		const uint8_t* palette = nullptr;
		int32_t colors = 0;
		stock::list < uint8_t > indices;

	};

	bool gif_is ( const uint8_t* bytes, int64_t size );

	bool gif_read ( const uint8_t* bytes, int64_t size, aseprite_file& out, stock::text& why );

	bool gif_blocks ( aseprite_reader& in, stock::list < uint8_t >& out );

	bool gif_unpack ( const uint8_t* from, int32_t size, int32_t least, stock::list < uint8_t >& out, int32_t wanted );

	int32_t gif_row ( const gif_frame& frame, int32_t stored );

	void gif_draw ( const gif_frame& frame, const gif_control& control, int32_t width, int32_t height, stock::list < uint8_t >& canvas );

	void gif_clear ( const gif_frame& frame, int32_t width, int32_t height, stock::list < uint8_t >& canvas );

}