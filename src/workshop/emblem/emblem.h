#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define EMBLEM_SAMPLES 4

namespace workshop {

	void emblem_pixels ( int32_t size, stock::list < uint32_t >& out );

	float emblem_cover ( float x, float y );

	bool emblem_inside_rounded ( float x, float y, float left, float top, float width, float height, float radius );

	uint32_t emblem_pack ( const float* color, float alpha );

}