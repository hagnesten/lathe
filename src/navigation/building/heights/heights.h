#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"

#define HEIGHTS_NONE -1
#define HEIGHTS_SKY 0x3FFFFFFF
#define HEIGHTS_GROUND -0x3FFFFFFF
#define HEIGHTS_CLIP_MOST 12

namespace navigation {

	struct height_span {

		int32_t low = 0;
		int32_t high = 0;
		float top = 0.0f;
		uint8_t area = 0;
		int32_t next = HEIGHTS_NONE;

	};

	struct height_field {

		int32_t cell_x = 0;
		int32_t cell_z = 0;
		int32_t width = 0;
		int32_t depth = 0;
		float cell_size = 0.2f;
		float cell_height = 0.1f;
		stock::list < int32_t > columns;
		stock::list < height_span > spans;
		int32_t free = HEIGHTS_NONE;

	};

	void heights_start ( height_field& field, int32_t cell_x, int32_t cell_z, int32_t width, int32_t depth, float cell_size, float cell_height );

	int32_t heights_take ( height_field& field );

	void heights_give ( height_field& field, int32_t span );

	void heights_add ( height_field& field, int32_t x, int32_t z, int32_t low, int32_t high, float top, uint8_t area, int32_t merge );

	int32_t heights_split ( const stock::vector3* points, int32_t count, int32_t axis, float line, stock::vector3* below, int32_t& below_count, stock::vector3* above );

	void heights_rasterize ( height_field& field, stock::vector3 a, stock::vector3 b, stock::vector3 c, uint8_t area, int32_t merge );

	uint8_t heights_area_of ( stock::vector3 a, stock::vector3 b, stock::vector3 c, float slope_cosine, uint8_t area );

	void heights_low_obstacles ( height_field& field, int32_t climb );

	void heights_ledges ( height_field& field, int32_t height, int32_t climb );

	void heights_low_ceilings ( height_field& field, int32_t height );

	int32_t heights_count ( const height_field& field, bool walkable );

}