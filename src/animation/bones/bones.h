#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "animation/affine/affine.h"

#define BONES_DEPTH 64

namespace animation {

	struct bone_shape {

		float length = 1.0f;
		float rest_position [ 2 ] = { 0.0f, 0.0f };
		float rest_angle = 0.0f;
		float rest_scale [ 2 ] = { 1.0f, 1.0f };

	};

	bool bones_is ( const world::world& in, world::entity one );

	bool bones_read ( const world::world& in, world::entity one, bone_shape& out );

	affine_2d bones_place ( const world::world& in, world::entity one );

	void bones_tip ( const world::world& in, world::entity one, double& x, double& y );

	world::entity bones_parent ( const world::world& in, world::entity one );

	void bones_under ( const world::world& in, world::entity root, stock::list < world::entity >& out );

	bool bones_rest ( world::world& in, world::entity one );

	bool bones_rest_take ( world::world& in, world::entity one );

	float bones_aim ( const world::world& in, world::entity one, double local_x, double local_y, double toward_x, double toward_y );

	float bones_distance ( double px, double py, double ax, double ay, double bx, double by );

}