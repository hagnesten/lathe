#pragma once

#include "stock/essentials/integers/integers.h"
#include "fonts/file/view/view.h"

#define CMAP_NO_ROMAN 0xFFFFFFFFu
#define CMAP_NO_VARIANT 0xFFFFFFFFu
#define CMAP_DEFAULT_VARIANT 0xFFFFFFFEu

namespace fonts {

	struct cmap_table {

		view main;
		view variants;
		int32_t format = 0;
		bool symbol = false;
		bool roman = false;

	};

	int32_t cmap_rank ( int32_t platform, int32_t encoding, int32_t format );

	bool cmap_check ( const view& sub, int32_t format );

	bool cmap_open ( const view& table, cmap_table& out );

	uint32_t cmap_segments ( const view& sub, uint32_t code );

	uint32_t cmap_trimmed ( const view& sub, uint32_t code );

	uint32_t cmap_groups ( const view& sub, uint32_t code, bool many_to_one );

	uint32_t cmap_roman ( uint32_t code );

	uint32_t cmap_find ( const cmap_table& map, uint32_t code );

	uint32_t cmap_variant ( const cmap_table& map, uint32_t code, uint32_t selector );

	uint32_t cmap_glyph ( const cmap_table& map, uint32_t code, uint32_t selector );

	bool cmap_selector ( uint32_t code );

}