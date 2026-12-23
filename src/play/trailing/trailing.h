#pragma once

#include "graphics/meshes/meshes.h"
#include "graphics/ribbons/ribbons.h"
#include "sdk/lathe/lathe.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"

#define TRAILING_POINTS_MOST 512
#define TRAILING_JUMP 4.0

namespace play {

	struct trail_point {

		stock::vector3d place;
		double laid = 0.0;
		int32_t starts = 0;
		int32_t ends = 0;

	};

	void trailing_step ( const lathe::trail_3d& of, const stock::vector3d& place, double now, stock::list < trail_point >& points );

	void trailing_tick ( world::world& in );

	void trailing_read ( const world::world& in, const lathe::trail_3d& of, stock::list < trail_point >& out );

	void trailing_edge ( const lathe::trail_3d& of, const stock::vector3& at, const stock::vector3& way, float age, graphics::ribbon_point ( &out ) [ 2 ] );

	bool trailing_draw ( const lathe::trail_3d& of, stock::list < trail_point >& points, double now, const stock::vector3d& origin, stock::list < graphics::ribbon_point >& ribbons, graphics::mesh_item& out );

	void trailing_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::ribbon_point >& ribbons, stock::list < graphics::mesh_item >& out );

}