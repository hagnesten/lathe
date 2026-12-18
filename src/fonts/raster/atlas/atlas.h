#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "fonts/raster/coverage/coverage.h"

#define ATLAS_PAGE_SIZE 1024
#define ATLAS_PADDING 1
#define ATLAS_SHIFTS 4

namespace fonts {

	struct atlas_entry {

		uint64_t key = 0;
		int32_t page = -1;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t left = 0;
		int32_t top = 0;

	};

	struct atlas_shelf {

		int32_t y = 0;
		int32_t height = 0;
		int32_t used = 0;

	};

	struct atlas_page {

		stock::list < uint8_t > pixels;
		stock::list < atlas_shelf > shelves;
		int32_t next_y = 0;
		int32_t dirty [ 4 ] = { 0, 0, 0, 0 };
		bool changed = false;

	};

	struct glyph_atlas {

		stock::list < atlas_page > pages;
		stock::list < atlas_entry > entries;
		stock::lookup found;
		raster_work work;
		coverage bitmap;
		int32_t page_size = ATLAS_PAGE_SIZE;
		int32_t pages_most = 16;

	};

	uint64_t atlas_key ( uint32_t face_id, uint32_t glyph, float pixels_per_em, int32_t shift );

	int32_t atlas_shift_of ( float fraction );

	bool atlas_place ( glyph_atlas& atlas, int32_t width, int32_t height, int32_t& page, int32_t& x, int32_t& y );

	bool atlas_glyph ( glyph_atlas& atlas, uint32_t face_id, const face& font, uint32_t glyph, float pixels_per_em, int32_t shift, atlas_entry& out );

	void atlas_clean ( glyph_atlas& atlas );

}