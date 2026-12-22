#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"
#include "play/session/session.h"
#include "world/replays/replays.h"

namespace play {

	struct game_tape {

		os::file out;
		stock::text path;
		world::world_replay kept;
		int64_t written = 0;

	};

	bool taping_open ( game_tape& of, const stock::text& path, play_state& from, const char* name, stock::text& why );

	bool taping_tick ( game_tape& of, play_state& from, int64_t tick, stock::text& why );

	bool taping_close ( game_tape& of, stock::text& why );

	bool taping_write ( game_tape& of, const stock::list < uint8_t >& bytes, stock::text& why );

}