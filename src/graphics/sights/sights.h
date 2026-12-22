#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/sprites/sprites.h"

#define SIGHTS_CORNERS_MOST 12
#define SIGHTS_NEAR 0.0001f
#define SIGHTS_LEAST 1.0e-9f

namespace graphics {

	struct picture_sight {

		float left = 1.0f;
		float top = 1.0f;
		float right = 0.0f;
		float bottom = 0.0f;
		float across = 0.0f;
		float down = 0.0f;

	};

	struct sight_corner {

		float x = 0.0f;
		float y = 0.0f;
		float w = 1.0f;
		float u = 0.0f;
		float v = 0.0f;

	};

	bool sights_seen ( const picture_sight& one );

	void sights_join ( picture_sight& into, const picture_sight& other );

	void sights_whole ( picture_sight& into, float across, float down );

	int32_t sights_cut ( const sight_corner* from, int32_t count, int32_t side, sight_corner* out );

	float sights_beyond ( const sight_corner& one, int32_t side );

	void sights_measure ( picture_sight& into, const sight_corner& a, const sight_corner& b, const sight_corner& c, float width, float height );

	void sights_polygon ( picture_sight& into, const sight_corner* corners, int32_t count, float width, float height );

	void sights_sprite ( picture_sight& into, const sprite& one, const float* window, const int32_t* clip );

	void sights_card ( picture_sight& into, const float* model, const float* view_projection, float width, float height );

}