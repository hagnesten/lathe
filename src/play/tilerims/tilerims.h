#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "play/tiling/tiling.h"

#define TILERIMS_STEPS 4096.0
#define TILERIMS_NEAR_MOST ( 9 * TILEWORK_CORNERS_MOST )

namespace play {

	struct tilerims_point {

		int32_t x = 0;
		int32_t y = 0;

	};

	struct tilerims_side {

		tilerims_point from;
		tilerims_point to;
		bool used = false;

	};

	struct tilerims_rims {

		stock::list < stock::vector2 > points;
		stock::list < int32_t > ends;

	};

	bool tilerims_before ( tilerims_point a, tilerims_point b );

	bool tilerims_same ( tilerims_point a, tilerims_point b );

	int64_t tilerims_turn ( tilerims_point a, tilerims_point b, tilerims_point c );

	bool tilerims_along ( tilerims_point a, tilerims_point b, tilerims_point c );

	bool tilerims_left_of ( tilerims_point before, tilerims_point at, tilerims_point a, tilerims_point b );

	int32_t tilerims_cell ( const tiling_map& map, const tilework_rules* rules, int32_t x, int32_t y, tilerims_point* out );

	void tilerims_split ( const tilerims_side& side, const tilerims_point* near, int32_t count, stock::list < tilerims_side >& out );

	int32_t tilerims_beside ( const tiling_map& map, int32_t stride, int32_t out [ 4 ] [ TILEWORK_CORNERS_MOST ] );

	void tilerims_sides ( const tiling_map& map, stock::list < tilerims_side >& out );

	void tilerims_cancel ( stock::list < tilerims_side >& sides );

	int32_t tilerims_next ( const stock::list < tilerims_side >& sides, tilerims_point before, tilerims_point at );

	void tilerims_trace ( const tiling_map& map, tilerims_rims& out );

}