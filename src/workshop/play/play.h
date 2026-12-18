#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "code/loader/host/host.h"

#define PLAY_STEP ( 1.0 / 60.0 )

namespace workshop {

	struct play_state {

		world::world* in = nullptr;
		world::schedule plan;
		code::module_host host;
		bool playing = false;
		bool paused = false;
		int64_t ticks = 0;
		stock::text problem;

		play_state ( ) = default;

		play_state ( const play_state& ) = delete;

		play_state& operator = ( const play_state& ) = delete;

		~play_state ( );

	};

	bool play_start ( play_state& state, const world::world& authored, const stock::list < code::module_entry >& modules );

	bool play_tick ( play_state& state );

	void play_stop ( play_state& state );

}