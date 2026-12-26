#pragma once

#include "stock/essentials/integers/integers.h"
#include "code/loader/host/host.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"

#define LAYING_SYSTEM "lathe_tiles"

namespace play {

	void laying_add ( world::schedule& plan, const world::type_registry* types, code::module_output* output = nullptr );

	void laying_tick ( world::system_context& context );

	uint32_t laying_tile_at ( const world::world& in, world::entity map, int32_t x, int32_t y );

	bool laying_tile_cell ( const world::world& in, world::entity map, const float* point, int32_t* cell );

	bool laying_tile_middle ( const world::world& in, world::entity map, int32_t x, int32_t y, float* point );

}