#pragma once

#include "stock/essentials/integers/integers.h"
#include "code/loader/host/host.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"

#define PURSUING_SYSTEM "lathe_follow_2d"
#define PURSUING_CATCH 3.0f

namespace play {

	void pursuing_add ( world::schedule& plan, const world::type_registry* types );

	void pursuing_tick ( world::system_context& context );

	bool pursuing_read ( const world::world& in, world::entity one, lathe::follow_2d& out );

	void pursuing_one ( world::world& in, world::entity one, float step );

	void pursuing_place ( world::world& in, world::entity one, double x, double y );

	lathe::entity pursuing_room ( world::world& in, double x, double y );

	bool pursuing_room_read ( const world::world& in, lathe::entity which, world::placed_transform& placed, lathe::room_2d& out );

	void pursuing_enter ( lathe::follow_2d& follow, lathe::entity room );

	float pursuing_ease ( const world::world& in, const lathe::follow_2d& follow );

	void pursuing_keep_in ( const world::world& in, lathe::entity which, double half_x, double half_y, double& x, double& y );

	void pursuing_frame ( const world::world& in, world::entity one, double half_x, double half_y, double& x, double& y );

}