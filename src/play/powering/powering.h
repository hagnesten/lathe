#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

#define POWERING_SYSTEM "lathe_powers"
#define POWERING_STEP ( 1.0 / 60.0 )
#define POWERING_TURNS_MOST 64

namespace play {

	void powering_add ( world::schedule& plan );

	void powering_tick ( world::system_context& context );

	void powering_stats ( lathe::stats& of, float step );

	void powering_effects ( lathe::effects& of, lathe::stats* on, float step );

	void powering_abilities ( lathe::abilities& of, float step );

}