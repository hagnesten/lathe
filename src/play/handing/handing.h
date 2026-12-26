#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "graphics/meshes/meshes.h"
#include "graphics/streaks/streaks.h"
#include "sdk/lathe/lathe.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "world/world/world.h"

#define HANDING_SYSTEM "lathe_hands_3d"
#define HANDING_SETTLE 0.08f
#define HANDING_DRAG 0.2f
#define HANDING_WALK 3.0f
#define HANDING_LEAP 30.0f
#define HANDING_FALL 2.5f

namespace play {

	struct drawing_eye;

	struct handing_pose {

		stock::quaternion turn;
		stock::vector3 shift;

	};

	void handing_add ( world::schedule& plan );

	void handing_tick ( world::system_context& context );

	void handing_step ( const world::placed_transform& eye, float step, lathe::hands_3d& of );

	world::entity handing_camera ( const world::world& in, world::entity one );

	handing_pose handing_posed ( const world::world& in, const lathe::hands_3d& of );

	bool handing_apart ( const world::world& in, const world::table& rows );

	void handing_gather ( world::world& in, const drawing_eye& eye, stock::list < graphics::mesh_item >& out );

	float handing_near ( world::world& in, world::entity seer );

	bool handing_seen ( const world::world& in, world::entity one, world::entity seer );

	void handing_warp ( const lathe::hands_3d& of, const handing_pose& pose, float field_y, const stock::quaternion& turn, stock::vector3 at, float* model );

	void handing_mover ( const world::world& in, world::entity one, const drawing_eye& eye, double back, graphics::streak_mover& mover );

}