#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "graphics/solids/solids.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "workshop/handling/handling.h"

#define LATCHING_REACH 24.0f
#define LATCHING_GRAB 12.0f
#define LATCHING_FAR 1.0e30f
#define LATCHING_MODELS_MOST 64

namespace workshop {

	struct latch_mesh {

		stock::text path;
		stock::list < stock::vector3 > points;
		stock::list < uint32_t > indices;
		stock::vector3 low;
		stock::vector3 high;

	};

	struct latch_shelf {

		stock::text root;
		stock::list < latch_mesh > solids;
		stock::list < latch_mesh > models;

	};

	struct latch_spot {

		world::entity on;
		double at [ 3 ] = { 0.0, 0.0, 0.0 };
		stock::vector3 normal = { 0.0f, 1.0f, 0.0f };
		float distance = LATCHING_FAR;

	};

	void latching_root ( latch_shelf& shelf, const stock::text& root );

	void latching_forget ( latch_shelf& shelf, const stock::text& path );

	const latch_mesh* latching_mesh ( latch_shelf& shelf, const world::world& in, world::entity one );

	const latch_mesh* latching_model ( latch_shelf& shelf, const char* path );

	void latching_bounds ( latch_mesh& made );

	void latching_place ( const world::placed_transform& placed, stock::vector3 local, double* out );

	bool latching_corner ( latch_shelf& shelf, const world::world& in, world::entity one, const handle_view& view, float px, float py, float& reach, latch_spot& out );

	bool latching_corner_near ( latch_shelf& shelf, const world::world& in, uint32_t scene, world::entity without, const handle_view& view, float px, float py, latch_spot& out );

	bool latching_surface ( latch_shelf& shelf, const world::world& in, uint32_t scene, world::entity without, const double* from, stock::vector3 toward, latch_spot& out );

	bool latching_strike ( const latch_mesh& mesh, stock::vector3 from, stock::vector3 toward, float& distance, stock::vector3& normal );

	bool latching_crosses ( const latch_mesh& mesh, stock::vector3 from, stock::vector3 toward, float most );

	float latching_foot ( latch_shelf& shelf, const world::world& in, world::entity one, stock::vector3 normal );

	bool latching_counts ( const world::world& in, uint32_t scene, world::entity without, world::entity one );

}