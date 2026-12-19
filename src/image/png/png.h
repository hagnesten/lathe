#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define PNG_SIGNATURE_BYTES 8
#define PNG_CHUNK_MOST 0x7FFFFFFF
#define PNG_PACK_FAST 4000000

namespace image {

	struct png_header {

		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 0;
		int32_t color = 0;
		int32_t interlace = 0;
		int32_t channels = 0;
		uint8_t palette [ 256 ] [ 4 ] = { };
		int32_t palette_count = 0;
		bool keyed = false;
		uint16_t key [ 3 ] = { 0, 0, 0 };
		bool linear = false;
		bool palette_alpha = false;

	};

	bool png_is ( const uint8_t* data, int64_t size );

	uint32_t png_load32 ( const uint8_t* at );

	void png_store32 ( stock::list < uint8_t >& out, uint32_t value );

	uint8_t png_paeth ( uint8_t left, uint8_t up, uint8_t corner );

	bool png_unfilter ( uint8_t kind, uint8_t* row, const uint8_t* prior, int64_t bytes, int32_t step );

	int32_t png_sample ( const uint8_t* row, int32_t index, int32_t depth );

	void png_put ( const png_header& header, const uint8_t* row, int32_t index, picture& into, int32_t x, int32_t y );

	status png_take ( png_header& header, const uint8_t* name, const uint8_t* body, uint32_t length );

	status png_unpack ( const png_header& header, const stock::list < uint8_t >& packed, int32_t width, int32_t height, picture& into );

	status png_read ( const uint8_t* data, int64_t size, picture& into );

	void png_chunk ( stock::list < uint8_t >& out, const char* name, const uint8_t* data, int64_t size );

	void png_filter ( const uint8_t* first, int64_t stride, int32_t width, int32_t height, int32_t step, bool wide, stock::list < uint8_t >& raw );

	bool png_pack ( const stock::list < uint8_t >& raw, stock::list < uint8_t >& packed );

	bool png_write ( const picture& from, stock::list < uint8_t >& into );

}