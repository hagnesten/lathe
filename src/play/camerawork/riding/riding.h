#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "sdk/lathe/lathe.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

#define RIDING_SYSTEM "lathe_camera_rig"
#define RIDING_CATCH 3.0f
#define RIDING_CLOSE 0.0001f
#define RIDING_FIELD 60.0f

namespace play {

	void riding_add ( world::schedule& plan );

	void riding_tick ( world::system_context& context );

	void riding_one ( world::world& in, world::entity one, float step );

	float riding_share ( float step, float seconds );

	float riding_distance ( const world::world& in, world::entity one, const lathe::camera_rig& of, float apart );

	stock::quaternion riding_turn ( float swing, float tilt );

	stock::quaternion riding_toward ( stock::vector3 ahead );

	float riding_clear ( world::world& in, const lathe::camera_rig& of, stock::vector3 from, stock::vector3 to );

	void riding_circle ( world::world& in, world::entity one, lathe::camera_rig& of, float distance, float step );

	bool riding_rail ( const world::world& in, lathe::camera_rig& of, float step, stock::vector3d& out );

}