#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "animation/skeletal/shelf/shelf.h"
#include "play/gesturing/gesturing.h"

#define ARRIVING_NEAREST 0.0001f

namespace play {

	struct arriving_span {

		float share = 0.0f;
		stock::vector3 rest;

	};

	bool arriving_covers ( const animation::shelf_model& model, const animation::machine& made, const lathe::gesture_3d& before, const lathe::gesture_3d& after, float step, arriving_span& out );

	void arriving_move ( world::world& in, world::entity one, const arriving_span& span );

	world::placed_transform arriving_target ( const world::world& in, const lathe::arrive_3d& to );

	float arriving_turn ( const lathe::arrive_3d& to, const world::placed_transform& body, const world::placed_transform& goal );

	stock::vector3 arriving_way ( const lathe::arrive_3d& to, const world::placed_transform& body, const world::placed_transform& goal );

	stock::vector3 arriving_level ( stock::vector3 way );

}