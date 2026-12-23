#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define FRAMING_LAYERS 32

namespace play {

	uint32_t framing_layer ( const world::world& in, world::entity one );

	uint32_t framing_sees ( const world::world& in, world::entity camera );

	bool framing_shown ( const world::world& in, world::entity one, uint32_t sees );

	bool framing_moved ( const world::world& in, uint64_t since );

}