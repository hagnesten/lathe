#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"

#define SLICES_MARK "#flat="
#define SLICES_FILE_MOST 67108864ll

namespace graphics {

	struct slice_spec {

		stock::text file;
		uint32_t index = 0;
		uint32_t columns = 1;
		uint32_t rows = 1;
		uint32_t layer = 0;
		uint32_t layers = 1;
		stock::text height;

	};

	stock::text slices_name ( const char* picture, uint32_t index, uint32_t columns, uint32_t rows, uint32_t layer, uint32_t layers, const char* height );

	bool slices_spec ( const stock::text& path, slice_spec& out );

	bool slices_number ( const stock::text& from, int32_t& at, uint32_t& out );

	bool slices_read ( const stock::text& root, const stock::text& file, uint32_t index, uint32_t columns, uint32_t rows, image::picture& out, stock::text& why );

	bool slices_make ( const stock::text& root, const slice_spec& spec, image::picture& out, stock::text& why );

	void slices_carve ( image::picture& color, const image::picture& height, uint32_t layer, uint32_t layers );

}