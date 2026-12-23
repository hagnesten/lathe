#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"

#define HULLS_BYTES 16
#define HULLS_REACH 255
#define HULLS_LEAST 8
#define HULLS_MOST 4096
#define HULLS_WORTH 0.9f

namespace graphics {

	struct sprite_hull {

		uint8_t corners [ HULLS_BYTES ] = { 0, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 };
		bool cut = false;

	};

	struct hull_shelf {

		int32_t width = 0;
		int32_t height = 0;
		stock::list < uint32_t > seen;
		stock::list < sprite_hull > made;
		stock::table < uint64_t, int32_t > places;
		bool cut = false;

	};

	struct hull_bounds {

		int32_t low_x = HULLS_REACH;
		int32_t low_y = HULLS_REACH;
		int32_t high_x = 0;
		int32_t high_y = 0;
		int32_t low_sum = HULLS_REACH * 2;
		int32_t high_sum = 0;
		int32_t low_difference = HULLS_REACH;
		int32_t high_difference = -HULLS_REACH;

	};

	void hulls_mark ( hull_shelf& shelf, const uint8_t* rgba, int32_t width, int32_t height );

	bool hulls_seen ( const hull_shelf& shelf, int32_t x, int32_t y );

	bool hulls_row ( const hull_shelf& shelf, int32_t y, int32_t left, int32_t right, int32_t& first, int32_t& last );

	void hulls_take ( hull_bounds& bounds, int32_t left, int32_t top, int32_t right, int32_t bottom );

	void hulls_shape ( const hull_bounds& bounds, bool flip_x, bool flip_y, sprite_hull& out );

	void hulls_fit ( const hull_shelf& shelf, const uint16_t* low, const uint16_t* high, sprite_hull& out );

	sprite_hull hulls_find ( hull_shelf& shelf, const uint16_t* low, const uint16_t* high );

}