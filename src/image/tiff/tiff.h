#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/fax/fax.h"
#include "image/inks/inks.h"
#include "image/picture/picture.h"

#define TIFF_TAGS_MOST 4096
#define TIFF_SAMPLES_MOST 8
#define TIFF_CHUNK_MOST 1073741824ll
#define TIFF_CODES 4096
#define TIFF_CODE_CLEAR 256
#define TIFF_CODE_END 257
#define TIFF_PLAIN 1
#define TIFF_FAX_ROWS 2
#define TIFF_FAX_LINES 3
#define TIFF_FAX_SHEET 4
#define TIFF_LZW 5
#define TIFF_JPEG 7
#define TIFF_ZLIB 8
#define TIFF_ZLIB_OLD 32946
#define TIFF_RUNS 32773
#define TIFF_WHITE_ZERO 0
#define TIFF_BLACK_ZERO 1
#define TIFF_RGB 2
#define TIFF_PALETTE 3
#define TIFF_CMYK 5
#define TIFF_YCBCR 6
#define TIFF_LAB 8
#define TIFF_LAB_PLAIN 9
#define TIFF_UNSIGNED 1
#define TIFF_SIGNED 2
#define TIFF_FLOAT 3
#define TIFF_PROFILE 34675
#define TIFF_ALPHA_TIMES 1

namespace image {

	struct tiff_entry {

		const uint8_t* at = nullptr;
		int64_t count = 0;
		int32_t type = 0;

	};

	struct tiff_page {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		bool big = false;
		bool wide = false;
		int64_t across = 0;
		int64_t down = 0;
		int64_t bits = 1;
		int64_t packing = TIFF_PLAIN;
		int64_t mixed = 0;
		bool turned_bits = false;
		int64_t look = TIFF_BLACK_ZERO;
		int64_t turned = 1;
		int64_t samples = 1;
		int64_t apart = 0;
		int64_t guess = 1;
		int64_t kind = TIFF_UNSIGNED;
		int64_t alpha = -1;
		int64_t chunk_wide = 0;
		int64_t chunk_high = 0;
		int64_t spread_x = 2;
		int64_t spread_y = 2;
		bool tiled = false;
		bool even = true;
		tiff_entry places;
		tiff_entry sizes;
		tiff_entry colors;
		tiff_entry tables;
		tiff_entry profile;
		inks_profile inks;

		uint64_t number ( const uint8_t* at, int32_t bytes ) const;

		int64_t value ( const tiff_entry& entry, int64_t index ) const;

		int64_t samples_together ( ) const;

		int64_t row_bytes ( ) const;

		int64_t chunk_bytes ( int64_t rows ) const;

		bool faxed ( ) const;

		bool lab ( ) const;

	};

	bool tiff_is ( const uint8_t* bytes, int64_t size );

	int32_t tiff_type_bytes ( int32_t type );

	status tiff_read ( const uint8_t* bytes, int64_t size, picture& into );

	status tiff_page_read ( tiff_page& page );

	void tiff_tag ( tiff_page& page, int32_t tag, const tiff_entry& entry );

	status tiff_check ( const tiff_page& page );

	bool tiff_unpack ( const tiff_page& page, const uint8_t* from, int64_t size, int64_t wanted, stock::list < uint8_t >& out );

	bool tiff_unpack_fax ( const tiff_page& page, const uint8_t* from, int64_t size, int64_t wanted, stock::list < uint8_t >& out );

	bool tiff_unpack_codes ( const uint8_t* from, int64_t size, int64_t wanted, stock::list < uint8_t >& out );

	void tiff_unguess ( const tiff_page& page, uint8_t* row );

	void tiff_unguess_floats ( const tiff_page& page, uint8_t* row, stock::list < uint8_t >& loose );

	void tiff_row ( const tiff_page& page, const uint8_t* row, float* out );

	float tiff_short_float ( uint32_t value );

	void tiff_unspread ( const tiff_page& page, const uint8_t* chunk, int64_t y, float* out );

	status tiff_jpeg ( const tiff_page& page, const uint8_t* from, int64_t size, picture& out );

	void tiff_lab ( const tiff_page& page, const float* samples, float* out );

	void tiff_colors ( const tiff_page& page, const float* samples, float* out );

}