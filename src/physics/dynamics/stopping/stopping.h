#pragma once

#include "stock/essentials/integers/integers.h"
#include "physics/collision/casting/casting.h"
#include "physics/dynamics/space/space.h"

#define STOPPING_CORE 0.5f
#define STOPPING_LEAST 0.02f

namespace physics {

	void stopping_run ( space& in );

	float stopping_inner ( const space& in, const shape& form );

	float stopping_part ( const space& in, int32_t index, float farthest );

	bool stopping_meets ( const space& in, const body& one, const shape& form, const body& other, const shape& target, stock::vector3 way, float& fraction );

	bool stopping_presses ( const space& in, stock::vector3 center, float core, stock::vector3 way, const shape& target, const pose& at );

	bool stopping_cast ( const space& in, const shape& form, const pose& start, stock::vector3 way, const shape& target, const pose& at, ray_hit& out );

}