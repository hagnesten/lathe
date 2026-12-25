#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"

namespace world {

	event_queue* events_queue ( world& in, int32_t type );

	bool events_post ( world& in, int32_t type, const void* bytes, int32_t size );

	bool events_post_later ( world& in, int32_t type, const void* bytes, int32_t size, int64_t ticks, entity who );

	void events_forget ( world& in, int32_t type, entity who );

	void events_release ( world& in, event_queue& queue, int64_t tick );

	void events_gained ( world& in, entity who, int32_t type );

	void events_lost ( world& in, entity who, int32_t type, const uint8_t* was );

	const uint8_t* events_read ( const world& in, int32_t type, int32_t& count );

	void events_advance ( world& in, bool ticks = true );

	void events_turn ( world& in, const stock::list < int32_t >& types, bool on );

}