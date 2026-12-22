#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "physics/dynamics/queries/queries.h"
#include "play/characters/characters.h"
#include "play/sharing/sharing.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/limbs/limbs.h"
#include "animation/skeletal/shelf/shelf.h"

#define POSTURE_SHORTEST 0.00001f

namespace play {

	struct posture_goal {

		world::entity holder;
		world::entity character;
		int32_t order = 0;
		uint64_t key = 0;

	};

	void posture_tick ( world::world& in, world::entity only = world::entity ( ), posed_sight* sight = nullptr );

	void posture_goals ( world::world& in, int32_t type, int32_t order_offset, world::entity only, stock::list < posture_goal >& out );

	bool posture_goal_read ( const world::world& in, world::entity holder, const animation::shelf_model& model, const world::placed_transform& body, animation::limb_goal& out, const posed_sight* sight );

	bool posture_lean ( const world::world& in, const stock::list < posture_goal >& goals, world::entity character, const animation::shelf_model& model, const world::placed_transform& body, animation::pose& posed, const posed_sight* sight );

	void posture_reach ( world::world& in, world::entity only, posed_sight* sight );

	void posture_feet ( world::world& in, world::entity only, posed_sight* sight );

	bool posture_foot ( const shared_space& around, const physics::query_filter& seen, world::entity character, const animation::shelf_model& model, const world::placed_transform& body, animation::pose& posed, int32_t foot, const uint8_t* cell, stock::vector3& wanted, float& drop );

	stock::vector3 posture_to_model ( const world::placed_transform& body, stock::vector3d point );

	stock::vector3d posture_to_world ( const world::placed_transform& body, stock::vector3 point );

	int32_t posture_joint ( const world::world& in, const uint8_t* cell, int32_t offset, const animation::skeleton& bones );

}