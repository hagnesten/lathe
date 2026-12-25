#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define EMBLEM_SAMPLES 8
#define EMBLEM_UNITS 128.0f
#define EMBLEM_MIDDLE 64.0f
#define EMBLEM_CORNER 28.0f
#define EMBLEM_REACH 0.92f
#define EMBLEM_TOOTH_STEP 0.523598776f
#define EMBLEM_HOLE 37.0f
#define EMBLEM_ROOT 48.5f
#define EMBLEM_TIP 58.5f
#define EMBLEM_ROOT_HALF 9.1f
#define EMBLEM_TIP_HALF 7.5f

namespace workshop {

	void emblem_pixels ( int32_t size, stock::list < uint32_t >& out );

	bool emblem_marked ( float x, float y );

	bool emblem_letter ( float x, float y );

	bool emblem_inside_rounded ( float x, float y, float left, float top, float width, float height, float radius );

	uint32_t emblem_pack ( const float* color, float alpha );

}