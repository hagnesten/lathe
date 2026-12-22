#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/positions/positions.h"
#include "stock/math/vectors/vectors.h"

#define MOTION_SETTLE 0.05
#define MOTION_JUMP 0.95f
#define MOTION_DOPPLER_MOST 4.0f

namespace play {

	struct motion {

		stock::vector3d place;
		stock::vector3 velocity;
		bool known = false;

	};

	void motion_follow ( motion& state, const stock::vector3d& place, double seconds, float sound_speed );

	float motion_doppler ( stock::vector3 listener, stock::vector3 source, stock::vector3 toward_source, float amount, float sound_speed );

}