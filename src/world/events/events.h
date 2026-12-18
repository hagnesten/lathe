#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"

namespace world {

	event_queue* events_queue ( world& in, int32_t type );

	bool events_post ( world& in, int32_t type, const void* bytes, int32_t size );

	const uint8_t* events_read ( const world& in, int32_t type, int32_t& count );

	void events_advance ( world& in );

}