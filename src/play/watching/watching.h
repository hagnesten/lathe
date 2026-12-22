#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "play/session/session.h"

namespace play {

	bool watching_open ( play_state& state, world::world_replay&& tape, const stock::list < code::module_entry >& modules, stock::text& why );

	bool watching_show ( play_state& state, int32_t index, stock::text& why );

	bool watching_next ( play_state& state );

	bool watching_go ( play_state& state, int64_t tick, stock::text& why );

	bool watching_side ( play_state& state, const stock::text& name, stock::text& why );

	int64_t watching_marked ( const play_state& state, int64_t tick );

	void watching_span ( play_state& state );

	stock::text watching_marks ( const play_state& state );

	stock::text watching_sides ( const play_state& state );

}