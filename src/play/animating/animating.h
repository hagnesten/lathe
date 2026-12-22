#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "play/characters/characters.h"

#define ANIMATING_SYSTEM "lathe_animate"
#define ANIMATING_STEP ( 1.0 / 60.0 )

namespace play {

	void animating_add ( world::schedule& plan );

	void animating_tick ( world::system_context& context );

	void animating_repose ( world::world& in );

	void animating_pose ( world::world& in, const character_work& one, posed_sight* sight = nullptr );

	void animating_pages ( world::world& in, float step );

	void animating_clips ( world::world& in, double step );

	uint32_t animating_page ( uint32_t first, uint32_t count, float rate, float time, bool loop );

}