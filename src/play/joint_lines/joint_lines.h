#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "physics/dynamics/joints/joints.h"
#include "play/sharing/sharing.h"

#define JOINT_LINES_SIZE 0.3f
#define JOINT_LINES_STEPS 24

namespace play {

	struct joint_sketch {

		physics::pose first;
		physics::pose second;
		stock::vector3d origin;
		float size = JOINT_LINES_SIZE;

	};

	bool joint_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out );

	bool joint_lines_place ( const world::world& in, const shared_joint& of, bool flat, joint_sketch& out );

	void joint_lines_range ( const physics::joint_traits& of, const joint_sketch& at, stock::list < stock::vector3d >& out );

	void joint_lines_turn ( const physics::joint_traits& of, const joint_sketch& at, stock::list < stock::vector3d >& out );

	void joint_lines_servo ( const world::world& in, world::entity one, physics::joint_kind kind, const joint_sketch& at, stock::list < stock::vector3d >& out );

	void joint_lines_reach ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out );

	void joint_lines_cone ( const physics::joint_traits& of, const joint_sketch& at, stock::list < stock::vector3d >& out );

	void joint_lines_axes ( const physics::joint_traits& of, const joint_sketch& at, stock::list < stock::vector3d >& out );

}