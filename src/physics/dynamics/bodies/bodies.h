#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/matrices/matrices.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/collision/tree/tree.h"

#define BODIES_LOCK_X 0x01u
#define BODIES_LOCK_Y 0x02u
#define BODIES_LOCK_Z 0x04u
#define BODIES_LOCK_ALL ( BODIES_LOCK_X | BODIES_LOCK_Y | BODIES_LOCK_Z )
#define BODIES_TURN_X 0x08u
#define BODIES_TURN_Y 0x10u
#define BODIES_TURN_Z 0x20u
#define BODIES_PLANE ( BODIES_LOCK_Z | BODIES_TURN_X | BODIES_TURN_Y )
#define BODIES_FIXED 0

namespace physics {

	enum class body_kind : uint8_t {

		STATIC,
		KINEMATIC,
		DYNAMIC

	};

	struct body_definition {

		body_kind kind = body_kind::DYNAMIC;
		stock::vector3 block;
		stock::vector3 position;
		stock::quaternion rotation;
		stock::vector3 velocity;
		stock::vector3 angular_velocity;
		float mass = 0.0f;
		float linear_damping = 0.0f;
		float angular_damping = 0.05f;
		float gravity_scale = 1.0f;
		uint32_t locks = 0;
		bool can_sleep = true;
		bool sleeping = false;
		float sleep_time = 0.0f;
		bool has_shape = true;
		shape collider;
		stock::list < shape > extras;
		uint64_t key = 0;
		uint64_t group = 0;
		stock::vector3 plane;
		int32_t frame = 0;

	};

	struct body {

		uint64_t key = 0;
		uint64_t group = 0;
		body_kind kind = body_kind::DYNAMIC;
		bool alive = false;
		bool sleeping = false;
		bool can_sleep = true;
		bool has_shape = false;
		uint32_t locks = 0;
		stock::vector3 block;
		pose place;
		stock::vector3 center;
		stock::vector3 local_center;
		stock::vector3 velocity;
		stock::vector3 angular_velocity;
		stock::vector3 force;
		stock::vector3 torque;
		float mass = 0.0f;
		float inverse_mass = 0.0f;
		stock::matrix3 inverse_inertia;
		float linear_damping = 0.0f;
		float angular_damping = 0.0f;
		float gravity_scale = 1.0f;
		float sleep_time = 0.0f;
		float reach = 0.0f;
		shape collider;
		int32_t extras = -1;
		int32_t proxy = TREE_ABSENT;
		bounds box;
		int32_t motion = BODIES_FIXED;
		int32_t frame = 0;
		stock::vector3 plane;

	};

	struct motion {

		stock::vector3 velocity;
		float linear_keep = 1.0f;
		stock::vector3 angular_velocity;
		float angular_keep = 1.0f;
		stock::vector3 delta_position;
		int32_t body = -1;
		stock::quaternion delta_rotation;
		stock::vector3 inverse_mass;
		bool moves = false;
		stock::matrix3 inverse_inertia;
		stock::vector3 plane;
		stock::vector3 pull;
		stock::vector3 twist;
		int32_t frame = 0;

	};

	void bodies_weigh ( body& one, mass_facts facts, float given_mass );

	void bodies_mass ( body& one, const hull* solid, float given_mass );

	void bodies_place ( body& one, const pose& place, stock::vector3 block );

	void bodies_stand ( body& one, const pose& place, stock::vector3 block );

	pose bodies_pose ( const body& one, stock::vector3 block );

	stock::vector3 bodies_center ( const body& one, stock::vector3 block );

	bounds bodies_bounds ( const body& one, stock::vector3 block );

	bool bodies_far ( const body& one );

	pose bodies_shape_pose ( const body& one );

	motion bodies_motion ( const body& one );

	void bodies_pull ( const body& one, stock::vector3 pull, float step, motion& out );

	stock::vector3 bodies_linear_free ( uint32_t locks );

	stock::vector3 bodies_angular_free ( uint32_t locks );

	stock::vector3 bodies_point_velocity ( const motion& one, stock::vector3 offset );

	stock::vector3 bodies_stuck ( const body& a, const body& b );

	stock::vector3 bodies_held ( const motion& one, stock::vector3 change );

	stock::matrix3 bodies_outer ( stock::vector3 axis );

	void bodies_apply ( motion& a, motion& b, stock::vector3 offset_a, stock::vector3 offset_b, stock::vector3 linear, stock::vector3 angular );

}