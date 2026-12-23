#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "sdk/lathe/lathe.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

#define FOLLOWING_SYSTEM "following"
#define FOLLOWING_DEPTH 64
#define FOLLOWING_CLOSE 0.000001f

namespace play {

	void following_add ( world::schedule& plan );

	void following_tick ( world::system_context& context );

	void following_settle ( world::world& in, world::entity one, stock::list < uint8_t >& waiting, int32_t depth );

	bool following_goal ( const world::world& in, world::entity one, const lathe::follow& how, world::placed_transform& out );

	stock::quaternion following_facing ( const lathe::follow& how, stock::vector3 toward, bool flat );

	bool following_put ( world::world& in, world::entity one, const lathe::follow& how, const world::placed_transform& goal );

	void following_hold ( const world::world& in, world::entity one, lathe::follow& how );

	bool following_leads ( const world::world& in, world::entity target, world::entity one );

}