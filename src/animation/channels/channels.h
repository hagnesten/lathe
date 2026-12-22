#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"

#define CHANNELS_X 0u
#define CHANNELS_Y 1u
#define CHANNELS_ANGLE 2u
#define CHANNELS_SCALE_X 3u
#define CHANNELS_SCALE_Y 4u
#define CHANNELS_PICTURE 5u
#define CHANNELS_ALPHA 6u
#define CHANNELS_FRAME 7u
#define CHANNELS_EVENT 8u
#define CHANNELS_COUNT 9u
#define CHANNELS_FIELD 0x10000u

namespace animation {

	const char* channels_name ( uint32_t channel );

	bool channels_find ( const char* name, uint32_t& out );

	bool channels_stepped ( uint32_t channel );

	bool channels_get ( const world::world& in, world::entity one, uint32_t channel, float& out );

	bool channels_set ( world::world& in, world::entity one, uint32_t channel, float value );

	const char* channels_picture ( const world::world& in, world::entity one );

	bool channels_picture_set ( world::world& in, world::entity one, const char* letters );

}