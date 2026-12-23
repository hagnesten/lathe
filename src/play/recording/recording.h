#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "play/session/session.h"

#define RECORDING_GAME "game"
#define RECORDING_SERVER "server"
#define RECORDING_MARK_LONGEST 600.0f
#define RECORDING_MARKS_A_TICK 64

namespace play {

	bool recording_start ( play_state& state, stock::text& why );

	void recording_note ( play_state& state, const lathe::input& used );

	void recording_cut ( play_state& state, int64_t tick );

	int32_t recording_ticks ( const play_state& state );

	bool recording_state ( world::reel& into, play_state& state, int64_t tick );

	void recording_mark ( void* recorder, const char* name, float before, float after );

	void recording_marks ( world::world_replay& into, play_state& state );

	void recording_end ( play_state& state );

	bool recording_save ( const world::world_replay& tape, const stock::text& path, stock::text& why );

	bool recording_open ( const world::world_replay& tape, const world::world* authored, const timing& time, const stock::list < code::module_entry >& modules, play_state& out, stock::text& why );

	void recording_given ( const world::world_replay& tape, int32_t index, play_state& into, lathe::input& given );

	world::replay_check recording_check ( const world::world_replay& tape, const world::world* authored, const timing& time, const stock::list < code::module_entry >& modules );

	bool recording_load ( const stock::text& path, world::world_replay& out, stock::text& why );

}