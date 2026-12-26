#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "graphics/meshes/meshes.h"
#include "world/links/transforms/transforms.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

#define ROWING_MOST 8192
#define ROWING_PATH_FINE 16

namespace play {

	struct row_copy {

		stock::vector3d position;
		stock::quaternion rotation;
		stock::vector3 scale = { 1.0f, 1.0f, 1.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float chance = 0.0f;

	};

	struct row_push {

		world::entity only;
		lathe::push_3d what;
		world::placed_transform placed;

	};

	int32_t rowing_count ( const lathe::rows_3d& what );

	float rowing_chance ( uint32_t seed, uint32_t which, uint32_t what );

	stock::quaternion rowing_turn ( stock::vector3 degrees );

	bool rowing_path ( const world::world& in, world::entity one, const lathe::rows_3d& what, stock::list < stock::vector3d >& out );

	void rowing_along ( const stock::list < stock::vector3d >& line, int32_t count, bool face, stock::list < row_copy >& out );

	void rowing_lay ( const world::world& in, world::entity one, const lathe::rows_3d& what, stock::list < row_copy >& out );

	void rowing_pushes ( world::world& in, stock::list < row_push >& out );

	float rowing_share ( const row_push& push, stock::vector3 local, double seconds );

	void rowing_push ( const row_push& push, double seconds, row_copy& copy );

	void rowing_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out );

}