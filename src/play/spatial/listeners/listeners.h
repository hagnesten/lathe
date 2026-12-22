#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "play/spatial/motion/motion.h"
#include "world/world/world.h"

#define LISTENERS_MOST 8
#define LISTENERS_CAMERA 0ull

namespace play {

	struct listener {

		uint64_t key = LISTENERS_CAMERA;
		stock::vector3d place;
		stock::quaternion turn;
		float volume = 1.0f;
		motion moving;
		bool seen = false;

	};

	void listeners_follow ( world::world& in, stock::list < listener >& all, double seconds, float sound_speed );

	listener& listeners_keep ( stock::list < listener >& all, uint64_t key );

}