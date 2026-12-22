#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "image/picture/picture.h"

#define REFLECTIONS_ACROSS 33
#define REFLECTIONS_ROUGHS 33
#define REFLECTIONS_ROWS 34
#define REFLECTIONS_TABLE_SAMPLES 128
#define REFLECTIONS_SAMPLES 32
#define REFLECTIONS_CUBE_SIDE 128
#define REFLECTIONS_CUBE_LEVELS 8
#define REFLECTIONS_WIDE 512
#define REFLECTIONS_LEVELS 5
#define REFLECTIONS_LEAST_SPREAD 0.002f

namespace graphics {

	struct reflection_cube {

		stock::list < stock::vector3 > levels [ REFLECTIONS_CUBE_LEVELS ];

	};

	struct reflection_ray {

		stock::vector3 toward = { };
		float weight = 0.0f;
		int32_t level = 0;

	};

	stock::vector2 reflections_spread_point ( int32_t index, int32_t count );

	stock::vector3 reflections_half ( stock::vector2 at, float rough );

	stock::vector2 reflections_strength ( float facing, float rough );

	stock::vector2 reflections_sky_share ( stock::vector3 toward, float rough );

	stock::vector2 reflections_sky_share_even ( stock::vector3 toward );

	void reflections_table ( stock::list < uint16_t >& out );

	float reflections_level_rough ( int32_t level );

	void reflections_cube_make ( const image::picture& panorama, reflection_cube& out );

	stock::vector3 reflections_cube_read ( const reflection_cube& from, int32_t level, stock::vector3 toward );

	void reflections_level_make ( const reflection_cube& from, int32_t level, image::picture& out );

}