#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/transforms/transforms.h"
#include "world/world/world.h"
#include "animation/skeletal/hitboxes/hitboxes.h"
#include "play/characters/characters.h"
#include "sdk/lathe/lathe.h"

#define HITTING_STRETCH 2.0f
#define HITTING_MARGIN 1.0f

namespace play {

	typedef void ( *hitting_pose ) ( void* given, world::world& in, world::entity one );

	struct hitting_poser {

		hitting_pose pose = nullptr;
		void* given = nullptr;
		posed_sight* sight = nullptr;

	};

	stock::transform hitting_body ( const world::world& in, world::entity one, const posed_sight* sight = nullptr );

	bool hitting_boxes ( const world::world& in, world::entity one, stock::list < animation::hit_capsule >& out, const posed_sight* sight = nullptr );

	bool hitting_ray ( world::world& in, stock::vector3 from, stock::vector3 toward, float reach, world::entity& who, animation::hit_found& out, world::entity skip = world::entity ( ), const hitting_poser* poser = nullptr );

	bool hitting_crosses ( const world::world& in, world::entity one, stock::vector3 from, stock::vector3 toward, float reach, const posed_sight* sight );

	bool hitting_parts ( world::world& in, const lathe::part_ray& ray, lathe::part_hit& out );

	bool hitting_parts_posed ( world::world& in, const lathe::part_ray& ray, const hitting_poser* poser, lathe::part_hit& out );

}