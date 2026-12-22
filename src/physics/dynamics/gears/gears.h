#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/dynamics/bodies/bodies.h"
#include "physics/dynamics/joints/joints.h"

#define GEARS_PARTS 4

namespace physics {

	struct gear_part {

		int32_t motion = BODIES_FIXED;
		stock::vector3 linear;
		stock::vector3 angular;

	};

	struct gear_row {

		gear_part parts [ GEARS_PARTS ];
		int32_t count = 0;
		float phase = 0.0f;

	};

	bool gears_can_turn ( const joint& one );

	bool gears_fit ( const stock::list < joint >& joints, const joint_traits& one );

	void gears_prepare ( joint& one, stock::list < joint >& joints, const stock::list < body >& bodies, const stock::list < motion >& motions, softness soft, float step );

	void gears_add ( gear_row& row, int32_t motion, stock::vector3 linear, stock::vector3 angular );

	gear_row gears_row ( const joint& one, const stock::list < joint >& joints, const stock::list < motion >& motions );

	void gears_apply ( const gear_row& row, float impulse, stock::list < motion >& motions );

	void gears_warm ( const joint& one, const stock::list < joint >& joints, stock::list < motion >& motions );

	void gears_solve ( joint& one, const stock::list < joint >& joints, stock::list < motion >& motions, bool use_bias );

	void gears_measure ( joint& one, const stock::list < joint >& joints, float inverse_step );

}