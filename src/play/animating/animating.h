#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"

#define ANIMATING_SYSTEM "lathe_animate"
#define ANIMATING_STEP ( 1.0 / 60.0 )

namespace play {

	void animating_add ( world::schedule& plan );

	void animating_tick ( world::system_context& context );

}