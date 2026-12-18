#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define HDR_HEADER_MOST 8192
#define HDR_RUN_SHORTEST 4
#define HDR_LITERAL_MOST 128
#define HDR_RUN_MOST 127
#define HDR_NEW_RUNS_LOWEST 8
#define HDR_NEW_RUNS_HIGHEST 32767
#define HDR_EXPONENT_BIAS 136

namespace image {

	struct hdr_header {

		int32_t width = 0;
		int32_t height = 0;
		bool bottom_up = false;
		int64_t pixels_at = 0;

	};

	extern const char hdr_signature [ 11 ];

	status hdr_read_header ( const uint8_t* data, int64_t size, hdr_header& into );

	status hdr_read ( const uint8_t* data, int64_t size, picture& into );

	status hdr_scanline ( const uint8_t* data, int64_t size, int64_t& at, int32_t width, uint8_t* out );

	status hdr_scanline_old ( const uint8_t* data, int64_t size, int64_t& at, int32_t width, uint8_t* out );

	void hdr_decode ( const uint8_t* rgbe, float* out );

	void hdr_encode ( const float* rgb, uint8_t* out );

	bool hdr_write ( const picture& from, stock::list < uint8_t >& into );

	void hdr_write_channel ( const uint8_t* values, int32_t count, stock::list < uint8_t >& into );

}