#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "physics/dynamics/bodies/bodies.h"
#include "physics/dynamics/joints/joints.h"

#define AXES_TURN_LEAST 0.05f
#define AXES_SWING_STILL 1.0e-5f

namespace physics {

	struct axes_row {

		stock::vector3 direction;
		float value = 0.0f;

	};

	struct axes_swing {

		axes_row rows [ 2 ];
		axes_row round;
		bool rounded = false;
		bool aligned = false;

	};

	bool axes_welded ( const joint& one );

	bool axes_pinned ( const joint& one );

	stock::vector3 axes_direction ( const joint_frame& now, int32_t axis );

	stock::vector3 axes_twist_direction ( const joint_frame& now );

	axes_swing axes_swing_of ( const joint& one, const joint_frame& now );

	stock::vector3 axes_turn_error ( const joint& one, const joint_frame& now );

	void axes_push ( const joint& one, const joint_frame& now, joint_push& out );

	void axes_solve ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias );

	void axes_pose ( joint& one, motion& a, motion& b, const joint_frame& now, float step );

	void axes_turn ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias );

	void axes_move ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias );

}