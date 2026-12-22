#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

#define SHADOWING_NUDGE 0.00001
#define SHADOWING_MARGIN 1.25
#define SHADOWING_ROUND_SIDES 8
#define SHADOWING_EDGES_MOST 65536

namespace play {

	struct shadow_edge {

		double ax = 0.0;
		double ay = 0.0;
		double bx = 0.0;
		double by = 0.0;
		int32_t caster = -1;

	};

	void shadowing_edges ( world::world& in, stock::list < shadow_edge >& out );

	void shadowing_outline ( const world::world& in, world::entity one, const world::placed_transform& placed, int32_t& caster, stock::list < shadow_edge >& out );

	void shadowing_shape ( const double* xs, const double* ys, int32_t count, int32_t caster, stock::list < shadow_edge >& out );

	bool shadowing_holds ( const stock::list < shadow_edge >& edges, int32_t caster, double x, double y );

	void shadowing_polygon ( double cx, double cy, double radius, const stock::list < shadow_edge >& edges, stock::list < double >& out );

	double shadowing_reach ( double cx, double cy, double dx, double dy, const shadow_edge& edge );

}