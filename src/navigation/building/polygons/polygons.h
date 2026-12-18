#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/math/vectors/vectors.h"
#include "navigation/building/outlines/outlines.h"

#define POLYGONS_SIDES 6
#define POLYGONS_NONE -1
#define POLYGONS_EDGE_SIDE -2
#define POLYGONS_CLIMB_MERGE 2
#define POLYGONS_FLAT_SHARE 0.5f

namespace navigation {

	struct polygon_point {

		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;
		float top = 0.0f;
		int32_t next_same = POLYGONS_NONE;

	};

	struct tile_polygon {

		int32_t corners [ POLYGONS_SIDES ] = { POLYGONS_NONE, POLYGONS_NONE, POLYGONS_NONE, POLYGONS_NONE, POLYGONS_NONE, POLYGONS_NONE };
		int32_t neighbors [ POLYGONS_SIDES ] = { POLYGONS_NONE, POLYGONS_NONE, POLYGONS_NONE, POLYGONS_NONE, POLYGONS_NONE, POLYGONS_NONE };
		int32_t count = 0;
		float plane [ 3 ] = { 0.0f, 0.0f, 0.0f };
		int32_t detail_first = 0;
		int32_t detail_count = 0;
		uint8_t area = 0;
		uint8_t spare [ 3 ] = { };

	};

	struct polygon_sample {

		int32_t x = 0;
		int32_t z = 0;
		float y = 0.0f;

	};

	struct polygon_cell {

		int32_t x = 0;
		int32_t z = 0;
		float top = 0.0f;
		int32_t region = 0;

	};

	struct polygon_shape {

		int32_t corners [ POLYGONS_SIDES ] = { };
		int32_t count = 0;

	};

	struct polygon_set {

		stock::list < polygon_point > points;
		stock::list < tile_polygon > polygons;
		stock::list < polygon_sample > samples;

	};

	int64_t polygons_area2 ( const outline_point& a, const outline_point& b, const outline_point& c );

	bool polygons_left ( const outline_point& a, const outline_point& b, const outline_point& c );

	bool polygons_left_on ( const outline_point& a, const outline_point& b, const outline_point& c );

	bool polygons_between ( const outline_point& a, const outline_point& b, const outline_point& c );

	bool polygons_crossing ( const outline_point& a, const outline_point& b, const outline_point& c, const outline_point& d );

	bool polygons_same ( const outline_point& a, const outline_point& b );

	bool polygons_clear_of_edges ( const stock::list < outline_point >& points, const stock::list < int32_t >& order, int32_t i, int32_t j );

	bool polygons_in_cone ( const stock::list < outline_point >& points, const stock::list < int32_t >& order, int32_t i, int32_t j );

	bool polygons_ear ( const stock::list < outline_point >& points, const stock::list < int32_t >& order, int32_t tip );

	bool polygons_triangulate ( const stock::list < outline_point >& points, stock::list < int32_t >& triangles );

	int64_t polygons_merge_value ( const stock::list < outline_point >& points, const polygon_shape& a, const polygon_shape& b, int32_t sides_most, int32_t& edge_a, int32_t& edge_b );

	polygon_shape polygons_join ( const polygon_shape& a, const polygon_shape& b, int32_t edge_a, int32_t edge_b );

	void polygons_merge ( const stock::list < outline_point >& points, const stock::list < int32_t >& triangles, int32_t sides_most, stock::list < polygon_shape >& out );

	int32_t polygons_point ( polygon_set& set, stock::table < uint64_t, int32_t >& found, int32_t x, int32_t y, int32_t z, float top );

	void polygons_build ( const open_field& field, const stock::list < outline >& outlines, int32_t sides_most, polygon_set& out );

	void polygons_cells ( const open_field& field, stock::list < polygon_cell >& cells, stock::list < int32_t >& firsts );

	void polygons_detail ( polygon_set& set, int32_t polygon, const polygon_cell* cells, int32_t count, stock::list < uint8_t >& taken, float tolerance );

	void polygons_fit ( const stock::list < stock::vector3 >& points, float* plane );

	float polygons_plane_at ( const float* plane, float u, float v );

	void polygons_link ( polygon_set& set, int32_t x_least, int32_t z_most, int32_t x_most, int32_t z_least );

	int32_t polygons_side_of ( const polygon_point& a, const polygon_point& b, int32_t x_least, int32_t z_most, int32_t x_most, int32_t z_least );

}