#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "navigation/building/heights/heights.h"
#include "navigation/building/sources/sources.h"

#define OPENINGS_NONE -1
#define OPENINGS_FAR 0xFFFF

namespace navigation {

	struct open_span {

		int32_t floor = 0;
		int32_t ceiling = HEIGHTS_SKY;
		float top = 0.0f;
		int32_t links [ 4 ] = { OPENINGS_NONE, OPENINGS_NONE, OPENINGS_NONE, OPENINGS_NONE };
		uint8_t area = 0;
		uint16_t region = 0;
		uint16_t distance = 0;

	};

	struct open_field {

		int32_t cell_x = 0;
		int32_t cell_z = 0;
		int32_t width = 0;
		int32_t depth = 0;
		int32_t border = 0;
		float cell_size = 0.2f;
		float cell_height = 0.1f;
		stock::list < int32_t > firsts;
		stock::list < int32_t > counts;
		stock::list < open_span > spans;

	};

	extern const int32_t openings_step_x [ 4 ];

	extern const int32_t openings_step_z [ 4 ];

	void openings_build ( const height_field& heights, int32_t height, int32_t climb, int32_t border, open_field& out );

	void openings_erode ( open_field& field, int32_t radius );

	void openings_mark ( open_field& field, const volume& one );

	int32_t openings_walkable ( const open_field& field );

}