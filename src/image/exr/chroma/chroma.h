#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "image/exr/reading/reading.h"

#define CHROMA_STEP_MOST 16

namespace image {

	struct exr_chroma {

		int32_t chosen [ 2 ] = { -1, -1 };
		int32_t x_step = 0;
		int32_t y_step = 0;
		int32_t left = 0;
		int32_t top = 0;
		int32_t wide = 0;
		int32_t high = 0;
		stock::list < float > planes [ 2 ];

	};

	bool chroma_find ( const exr_part& part, exr_chroma& out, int32_t* chosen, int32_t& shown );

	void chroma_place ( const exr_part& part, const exr_box& box, const uint8_t* from, exr_chroma& into );

	void chroma_settle ( const exr_part& part, const exr_chroma& chroma, picture& into );

	void chroma_weights ( const float* primaries, float* out );

	float chroma_at ( const exr_chroma& chroma, int32_t which, int32_t x, int32_t y );

	float exr_value ( const uint8_t* at, exr_sample kind );

	int32_t exr_down ( int32_t value, int32_t step );

}