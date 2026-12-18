#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define TGA_HEADER 18
#define TGA_FOOTER 26
#define TGA_EXTENSION 495
#define TGA_NO_IMAGE 0
#define TGA_MAPPED 1
#define TGA_TRUE_COLOR 2
#define TGA_GRAY 3
#define TGA_PACKED 8
#define TGA_RIGHT_TO_LEFT 0x10
#define TGA_TOP_TO_BOTTOM 0x20
#define TGA_ALPHA_NONE 0
#define TGA_ALPHA_USEFUL 3
#define TGA_ALPHA_PREMULTIPLIED 4

namespace image {

	struct tga_header {

		int32_t id_length = 0;
		int32_t map_type = 0;
		int32_t kind = 0;
		bool packed = false;
		int32_t map_first = 0;
		int32_t map_length = 0;
		int32_t map_bits = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t bits = 0;
		int32_t alpha_bits = 0;
		bool right_to_left = false;
		bool top_to_bottom = false;
		int64_t map_at = 0;
		int64_t pixels_at = 0;
		int32_t alpha_kind = -1;

	};

	extern const char tga_signature [ 18 ];

	status tga_read_header ( const uint8_t* data, int64_t size, tga_header& into );

	void tga_color ( const uint8_t* from, int32_t bits, uint8_t out [ 4 ] );

	status tga_read ( const uint8_t* data, int64_t size, picture& into );

	int32_t tga_run_length ( const uint8_t* line, int32_t count, int32_t step );

	bool tga_write ( const picture& from, stock::list < uint8_t >& into, bool packed = false );

}