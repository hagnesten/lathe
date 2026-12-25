#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define PACKING_NONE -1
#define PACKING_WIDTHS 8
#define PACKING_GRAIN 4

namespace models {

	struct pack_step {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;

	};

	struct pack_rect {

		int32_t width = 0;
		int32_t height = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t page = PACKING_NONE;
		bool turned = false;

	};

	struct pack_page {

		int32_t width = 0;
		int32_t height = 0;

	};

	struct pack_before {

		const pack_rect* rects = nullptr;

		bool operator ( ) ( int32_t a, int32_t b ) const;

	};

	bool packing_lay ( stock::list < pack_rect >& rects, int32_t gap, int32_t most, stock::list < pack_page >& pages );

	int32_t packing_try ( stock::list < pack_rect >& rects, const stock::list < int32_t >& order, int32_t gap, int32_t width, int32_t most, int32_t page, stock::list < int32_t >& left );

	bool packing_spot ( const stock::list < pack_step >& steps, int32_t across, int32_t up, int32_t width, int32_t& step, int32_t& top, int64_t& lost );

	void packing_raise ( stock::list < pack_step >& steps, int32_t step, int32_t width, int32_t top );

}