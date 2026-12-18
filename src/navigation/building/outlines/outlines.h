#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "navigation/building/openings/openings.h"

#define OUTLINES_WALK_MOST 65536

namespace navigation {

	struct outline_point {

		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;
		float top = 0.0f;
		int32_t across = 0;
		int32_t raw = -1;

	};

	struct outline {

		int32_t region = 0;
		uint8_t area = 0;
		stock::list < outline_point > points;

	};

	void outlines_build ( const open_field& field, int32_t region_count, float edge_error, int32_t edge_length, stock::list < outline >& out );

	void outlines_edges ( const open_field& field, stock::list < uint8_t >& edges );

	void outlines_walk ( const open_field& field, int32_t x, int32_t z, int32_t span, int32_t side, stock::list < uint8_t >& edges, stock::list < outline_point >& raw );

	void outlines_corner ( const open_field& field, int32_t span, int32_t side, int32_t& y, float& top );

	void outlines_simplify ( const stock::list < outline_point >& raw, float edge_error, int32_t edge_length, stock::list < outline_point >& out );

	float outlines_deviation ( const outline_point& point, const outline_point& from, const outline_point& to );

	int64_t outlines_area ( const stock::list < outline_point >& points );

}