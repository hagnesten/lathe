#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/hulls/hulls.h"

#define OUTLINES_SAME 0.0001f
#define OUTLINES_NONE -1

namespace physics {

	struct outline_loop {

		stock::list < int32_t > corners;

	};

	void outlines_clean ( stock::list < stock::vector2 >& points, bool closed );

	float outlines_area ( const stock::list < stock::vector2 >& points );

	void outlines_reverse ( stock::list < stock::vector2 >& points );

	float outlines_corner ( stock::vector2 a, stock::vector2 b, stock::vector2 c );

	bool outlines_cross ( const stock::list < stock::vector2 >& points );

	void outlines_split ( const stock::list < stock::vector2 >& points, stock::list < outline_loop >& out );

	int32_t outlines_ear ( const stock::list < stock::vector2 >& points, const stock::list < int32_t >& left );

	bool outlines_join ( const stock::list < stock::vector2 >& points, outline_loop& into, const outline_loop& other );

	bool outlines_solid ( const stock::list < stock::vector2 >& points, const outline_loop& loop, float depth, hull& out );

	void outlines_ground ( const stock::list < stock::vector2 >& points, bool closed, float depth, stock::list < stock::vector3 >& corners, stock::list < int32_t >& faces );

}