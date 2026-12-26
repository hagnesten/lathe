#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "image/aseprite/reading/reading.h"
#include "image/picture/picture.h"
#include "image/psd/reading/reading.h"

#define TILESHEET_ACROSS 16
#define TILESHEET_ROWS_MOST 256
#define TILESHEET_SIDE_MOST 16384
#define TILESHEET_TILE_MOST 4096

namespace image {

	struct tilesheet {

		picture pixels;
		int32_t columns = 0;
		int32_t rows = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	bool tilesheet_read ( const uint8_t* bytes, int64_t size, const char* value, tilesheet& out, stock::text& why );

	bool tilesheet_size ( const char* value, int32_t& width, int32_t& height );

	bool tilesheet_room ( tilesheet& out, stock::text& why );

	const aseprite_tileset* tilesheet_named ( const aseprite_file& file, const char* name );

	bool tilesheet_set ( const aseprite_file& file, const char* name, tilesheet& out, stock::text& why );

	bool tilesheet_blocks ( int32_t canvas_width, int32_t canvas_height, int32_t layers, tilesheet& out, int32_t& block, stock::text& why );

	bool tilesheet_cels ( const aseprite_file& file, tilesheet& out, stock::text& why );

	bool tilesheet_layers ( const psd_file& file, const uint8_t* bytes, tilesheet& out, stock::text& why );

	void tilesheet_lay ( const picture& from, int32_t left, int32_t top, int32_t first, int32_t high, picture& onto );

}