#pragma once

#include "play/session/session.h"

namespace play {

	bool altering_open ( const play_state& state, stock::text& why );

	bool altering_write ( world::world& in, uint64_t id, const char* path, const char* values, stock::text& why );

	bool altering_set ( play_state& state, uint64_t id, const char* path, const char* values, stock::text& why );

	void altering_note ( play_state& state, uint64_t id, const stock::text& path, const stock::text& values );

	bool altering_again ( play_state& state, stock::text& why );

	void altering_forget ( play_past& past, int64_t before, int64_t after );

}