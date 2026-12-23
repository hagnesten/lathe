#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/transforms/transforms.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/hitboxes/hitboxes.h"
#include "animation/skeletal/ragdolls/ragdolls.h"

#define RAGDOLLING_KEY 0x4000000000000000ull

namespace play {

	struct ragdolling_push {

		world::entity who;
		stock::vector3 point;
		stock::vector3 push;

	};

	struct ragdolling_doll {

		world::entity one;
		const animation::shelf_model* model = nullptr;
		animation::ragdoll_plan plan;
		animation::ragdoll_state state;
		animation::ragdoll_state wanted;
		lathe::ragdoll_3d set;
		stock::list < int32_t > bodies;
		stock::list < int32_t > joints;
		stock::transform body;
		int32_t frame = 0;
		uint32_t layer = RAGDOLLS_PARTS_MOST;

	};

	void ragdolling_tick ( world::world& in, float step, jobs::pool* workers );

	stock::transform ragdolling_body ( const world::world& in, world::entity one );

	void ragdolling_hits ( world::world& in, stock::list < ragdolling_push >& out );

	bool ragdolling_plan ( const world::world& in, const uint8_t* cell, const animation::shelf_model& model, animation::ragdoll_plan& out );

	void ragdolling_calm ( world::world& in, world::entity one, const animation::shelf_model& model, const stock::list < ragdolling_push >& pushes, float step );

	void ragdolling_simulate ( world::world& in, stock::list < ragdolling_doll >& dolls, const stock::list < ragdolling_push >& pushes, float step, jobs::pool* workers );

	void ragdolling_repose ( world::world& in );

	bool ragdolling_limp_pose ( const world::world& in, world::entity one, const animation::shelf_model& model, animation::pose& posed );

	bool ragdolling_calm_pose ( const world::world& in, world::entity one, const animation::shelf_model& model, animation::pose& posed );

}