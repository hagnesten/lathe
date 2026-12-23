#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "program/tailing/tailing.h"
#include "ship/player/player.h"

namespace program {

	void revising_start ( tailing_state& state, ship::player_state& played );

	bool revising_names ( const tailing_state& state, const stock::text& relative, const stock::text& file );

	bool revising_take ( tailing_state& state, const stock::text& relative, ship::player_state& played );

	bool revising_scene ( tailing_state& state, ship::player_state& played, stock::text& why );

	bool revising_pattern ( const stock::text& relative, ship::player_state& played, stock::text& why );

	bool revising_controls ( const tailing_state& state, ship::player_state& played, stock::text& why );

	bool revising_text ( const stock::text& path, stock::text& out );

}