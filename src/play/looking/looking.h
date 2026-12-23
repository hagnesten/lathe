#pragma once

#include "play/session/session.h"

namespace play {

	bool looking_held ( const play_state& state );

	bool looking_bound ( const play_state& state );

	void looking_blind ( gui::pointer_state& pointer );

}