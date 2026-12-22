#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/swaying/swaying.h"

namespace play {

	void swaying_tick ( world::world& in, float step );

	animation::sway_rule swaying_rule ( const world::world& in, world::entity holder, const animation::skeleton& bones );

	void swaying_around ( const world::world& in, world::entity character, const stock::list < int32_t >& chain, stock::list < animation::hit_capsule >& out );

	void swaying_tips_read ( const world::world& in, world::entity holder, stock::list < animation::sway_tip >& out );

	void swaying_tips_write ( world::world& in, world::entity holder, const stock::list < animation::sway_tip >& tips );

}