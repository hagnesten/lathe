#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/replays/replays.h"
#include "match/hosted/hosted.h"

#define REPEATING_TICKS 64
#define REPEATING_PLAYERS_MOST 65536

namespace match {

	void repeating_begin ( world::world_replay& into, hosted& of, const match_game& game );

	void repeating_keep ( world::world_replay& into, hosted& of, int32_t least );

	bool repeating_open ( const world::world_replay& tape, const match_game& game, net::wire_hub& nowhere, hosted& out, stock::text& why );

	bool repeating_same ( const world::reel& from, world::reel_view& view, int32_t index, const world::world& now, stock::text& differs );

	world::replay_check repeating_run ( const world::world_replay& tape, const match_game& game );

}