#pragma once

#include "ship/player/player.h"

#define CONTROLS_FILE "controls.actions"

namespace ship {

	bool controls_path ( const char* program, stock::text& out );

	bool controls_load ( play::play_state& play, const stock::text& path, stock::text& why );

	bool controls_keep ( player_state& state, const stock::text& path );

}