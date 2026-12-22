#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/transforms/transforms.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/ties/ties.h"

namespace play {

	void tying_tick ( world::world& in, world::entity only = world::entity ( ) );

	bool tying_rule ( const world::world& in, world::entity holder, world::entity character, const animation::skeleton& bones, animation::tie_rule& out );

	bool tying_place ( const world::world& in, world::entity target, const char* source, const world::placed_transform& body, stock::transform& out );

}