#pragma once

#include "physics/dynamics/arms/arms.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define SERVING_SAME 1.0e-3f

namespace play {

	void serving_read ( const world::world& in, world::entity one, shared_joint& out );

	void serving_run ( world::world& in, shared_space& of, float step );

	void serving_reach ( world::world& in, shared_space& of, world::entity one );

	void serving_arm ( const shared_space& of, int32_t body, physics::arm& out, stock::list < int32_t >& joints );

	int32_t serving_holder ( const shared_space& of, int32_t body );

	bool serving_aim ( const world::world& in, const lathe::servo_reach& what, world::entity within, stock::vector3 block, bool flat, physics::arm_goal& out );

	void serving_target ( world::world& in, world::entity one, float target );

	void serving_move ( world::world& in, shared_space& of, const shared_joint& one, float step );

}