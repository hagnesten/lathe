#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/quaternions/quaternions.h"
#include "physics/dynamics/space/space.h"
#include "animation/skeletal/ragdolls/ragdolls.h"

#define MUSCLES_RATE 20.0f
#define MUSCLES_FIRM 30.0f
#define MUSCLES_STRONGEST 60.0f
#define MUSCLES_LIFT 60.0f
#define MUSCLES_UPRIGHT 12.0f
#define MUSCLES_WEIGHT 9.81f
#define MUSCLES_SETTLE 0.2f
#define MUSCLES_HERTZ 8.0f
#define MUSCLES_SPIN 600.0f
#define MUSCLES_PASSES 8

namespace animation {

	struct muscles_side {

		float mass = 0.0f;
		float load = 0.0f;
		stock::vector3 lean;
		stock::matrix3 inertia;

	};

	struct muscles_turn {

		float used = 0.0f;
		stock::vector3 shift;
		stock::vector3 below;
		stock::vector3 above;

	};

	struct muscles_goal {

		int32_t part = 0;
		float left = 0.0f;
		stock::vector3 block;
		stock::vector3 joint;
		stock::vector3 axis;
		stock::vector3 spin;
		muscles_side below;
		muscles_side above;

	};

	struct muscles_hold {

		int32_t body = -1;
		float share = 0.0f;
		float lift = 0.0f;
		float turn = 0.0f;
		stock::vector3 block;
		stock::vector3 place;
		stock::quaternion facing;
		stock::vector3 support;
		stock::vector3 velocity;
		stock::vector3 spin;
		stock::list < float > held;

	};

	void muscles_drive ( physics::space& space, const ragdoll_plan& plan, const ragdoll_state& wanted, const stock::list < int32_t >& bodies, int32_t frame, uint64_t key, float muscle, float carry, float step );

	void muscles_goals ( const physics::space& space, const ragdoll_plan& plan, const ragdoll_state& wanted, const stock::list < int32_t >& bodies, float muscle, float step, stock::list < muscles_goal >& out );

	muscles_hold muscles_carried ( physics::space& space, const ragdoll_plan& plan, const ragdoll_state& wanted, const stock::list < int32_t >& bodies, float carry, float step );

	void muscles_hang ( physics::space& space, const stock::list < int32_t >& bodies, const muscles_hold& hold, float hanging, int32_t frame, uint64_t key, float carry );

	float muscles_support ( physics::space& space, const ragdoll_plan& plan, const stock::list < int32_t >& bodies, float muscle, float step, muscles_hold& hold, stock::list < muscles_goal >& goals );

	void muscles_pull ( physics::space& space, const ragdoll_plan& plan, const stock::list < int32_t >& bodies, muscles_goal& goal );

	void muscles_steady ( physics::space& space, const stock::list < int32_t >& bodies, muscles_hold& hold );

	stock::vector3 muscles_spend ( stock::vector3 change, float& left );

	stock::vector3 muscles_way ( stock::quaternion from, stock::quaternion to );

	bool muscles_under ( const ragdoll_plan& plan, int32_t part, int32_t top );

	void muscles_weigh ( const physics::body& one, stock::vector3 arm, muscles_side& into );

	float muscles_turned ( const muscles_side& side );

	muscles_turn muscles_share ( const muscles_side& below, const muscles_side& above, stock::vector3 change, float most );

}