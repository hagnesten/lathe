#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define BMP_FILE_HEADER 14
#define BMP_CORE_HEADER 12
#define BMP_INFO_HEADER 40
#define BMP_V4_HEADER 108
#define BMP_RGB 0
#define BMP_RLE8 1
#define BMP_RLE4 2
#define BMP_BITFIELDS 3
#define BMP_JPEG 4
#define BMP_PNG 5
#define BMP_ALPHA_BITFIELDS 6
#define BMP_SRGB_SPACE 0x73524742u
#define BMP_PIXELS_PER_METER 2835

namespace image {

	struct bmp_channel {

		uint32_t mask = 0;
		int32_t shift = 0;
		int32_t bits = 0;

	};

	struct bmp_header {

		int32_t width = 0;
		int32_t height = 0;
		bool top_down = false;
		int32_t bits = 0;
		uint32_t compression = BMP_RGB;
		int64_t pixels_at = 0;
		int64_t palette_at = 0;
		int32_t palette_count = 0;
		int32_t palette_entry = 4;
		bmp_channel channels [ 4 ];
		bool alpha_mask = false;
		bool alpha_guess = false;

	};

	bool bmp_is ( const uint8_t* data, int64_t size );

	bool bmp_channel_make ( uint32_t mask, bmp_channel& into );

	uint8_t bmp_channel_take ( uint32_t value, const bmp_channel& from );

	status bmp_read_header ( const uint8_t* data, int64_t size, bmp_header& into );

	status bmp_read_plain ( const uint8_t* data, int64_t size, const bmp_header& header, const uint8_t* palette, picture& into );

	status bmp_read_packed ( const uint8_t* data, int64_t size, const bmp_header& header, const uint8_t* palette, picture& into );

	status bmp_read ( const uint8_t* data, int64_t size, picture& into );

	bool bmp_write ( const picture& from, stock::list < uint8_t >& into );

}