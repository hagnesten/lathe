#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"

namespace stock {

	struct polygon_box {

		float low_x = 0.0f;
		float low_y = 0.0f;
		float high_x = 0.0f;
		float high_y = 0.0f;

	};

	float polygon_cross ( vector2 origin, vector2 a, vector2 b );

	int32_t polygon_hull ( const vector2* points, int32_t count, list < vector2 >& out );

	float polygon_area ( const vector2* points, int32_t count );

	polygon_box polygon_bounds ( const vector2* points, int32_t count );

	bool polygon_holds ( const vector2* points, int32_t count, vector2 at );

	bool polygon_is_box ( const vector2* points, int32_t count, float slack, polygon_box& out );

	bool polygon_span ( const vector2* points, int32_t count, float x, float& low, float& high );

	void polygon_weld ( list < float >& values, float weld );

	int32_t polygon_slot ( const list < float >& values, float value );

	bool polygon_boxes_touch ( const polygon_box& a, const polygon_box& b, float weld );

	void polygon_union ( const list < polygon_box >& boxes, float weld, list < polygon_box >& out );

	void polygon_union_group ( const list < polygon_box >& boxes, const list < int32_t >& members, float weld, list < polygon_box >& out );

}