#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "image/aseprite/reading/reading.h"
#include "image/picture/picture.h"

#define WEBP_HEAD 12
#define WEBP_CHUNK_HEAD 8
#define WEBP_CANVAS_CHUNK 10
#define WEBP_FRAME_CHUNK 16
#define WEBP_MOVES 2
#define WEBP_CLEARS 1
#define WEBP_REPLACES 2

namespace image {

	struct webp_chunk {

		const uint8_t* kind = nullptr;
		const uint8_t* bytes = nullptr;
		int64_t size = 0;

		bool is ( const char* name ) const;

	};

	bool webp_is ( const uint8_t* bytes, int64_t size );

	bool webp_moves ( const uint8_t* bytes, int64_t size );

	status webp_read ( const uint8_t* bytes, int64_t size, picture& into );

	bool webp_frames ( const uint8_t* bytes, int64_t size, aseprite_file& out, stock::text& why );

	bool webp_next ( const uint8_t* bytes, int64_t size, int64_t& at, webp_chunk& out );

	int32_t webp_three ( const uint8_t* bytes );

	status webp_picture ( const uint8_t* bytes, int64_t size, picture& into );

	status webp_still ( const uint8_t* bytes, int64_t size, picture& into );

	status webp_clear_read ( const webp_chunk& chunk, picture& into );

	void webp_clear_undo ( int32_t kind, int32_t width, int32_t height, uint8_t* values );

	void webp_draw ( const picture& from, int32_t x, int32_t y, bool replaces, int32_t width, uint8_t* canvas );

}