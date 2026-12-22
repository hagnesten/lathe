#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "net/peers/frames/frames.h"

#define ORDERING_PROOFS 8
#define ORDERING_COMMANDS_WAITING 64
#define ORDERING_FRAMES_BYTES 1000
#define ORDERING_WORLD_AGAIN 5000000000ll
#define ORDERING_TOO_LARGE "the world is too large to send to a player who joins"

namespace net {

	struct server_side;

	struct peer_proof {

		int64_t tick = -1;
		uint64_t hash = 0;

	};

	struct peer_place {

		bool given = false;
		int64_t given_at = 0;
		int64_t acked = -1;
		stock::list < peer_command > waiting;

	};

	struct peer_order {

		stock::list < peer_frame > kept;
		peer_frame next;
		stock::list < peer_place > places;
		peer_proof proofs [ ORDERING_PROOFS ];
		int64_t differing = 0;
		int64_t dropped = 0;

	};

	void ordering_start ( peer_order& of, int32_t places );

	bool ordering_tick ( server_side& of, int64_t now );

	void ordering_frame ( server_side& of, peer_frame& out );

	void ordering_hear ( server_side& of, int32_t slot, stock::pack_reader& in, uint8_t kind, int64_t now );

	void ordering_give ( server_side& of, int64_t now );

	void ordering_send ( server_side& of, int32_t slot );

}