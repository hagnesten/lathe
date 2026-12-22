#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "play/session/session.h"

#define RECORDING_GAME "game"
#define RECORDING_SERVER "server"

namespace play {

	bool recording_start ( play_state& state, stock::text& why );

	void recording_note ( play_state& state, const lathe::input& used );

	void recording_cut ( play_state& state, int64_t tick );

	int32_t recording_ticks ( const play_state& state );

	bool recording_state ( world::reel& into, play_state& state, int64_t tick );

	void recording_end ( play_state& state );

	bool recording_save ( const world::world_replay& tape, const stock::text& path, stock::text& why );

	world::replay_check recording_check ( const world::world_replay& tape, const timing& time, const stock::list < code::module_entry >& modules );

	bool recording_load ( const stock::text& path, world::world_replay& out, stock::text& why );

}