#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/reels/reels.h"

#define REPLAYS_MAGIC 0x504C5257u
#define REPLAYS_VERSION 2u
#define REPLAYS_REELS_MOST 256
#define REPLAYS_MARKS_MOST 65536
#define REPLAYS_PIECES 3u
#define REPLAYS_PIECE_REEL 1u
#define REPLAYS_PIECE_STRETCH 2u
#define REPLAYS_PIECE_MARK 3u
#define REPLAYS_PIECE_START 4u
#define REPLAYS_PIECE_CAUSES 5u

namespace world {

	struct replay_mark {

		int64_t tick = 0;
		int64_t from = 0;
		int64_t to = 0;
		stock::text name;

	};

	struct world_replay {

		stock::text input_name;
		int32_t input_size = 0;
		stock::list < uint8_t > start;
		stock::list < uint8_t > inputs;
		stock::list < uint64_t > hashes;
		stock::list < reel > reels;
		stock::list < replay_mark > marks;
		stock::list < stock::list < uint8_t > > causes;

	};

	struct replay_check {

		bool fine = false;
		int32_t ticks = 0;
		int32_t first_bad = -1;
		uint64_t wanted = 0;
		uint64_t got = 0;
		stock::text problem;

	};

	bool replay_begin ( world_replay& tape, const world& from, int32_t input_type );

	bool replay_tick ( world_replay& tape, world& in, schedule& plan, jobs::pool* on, const void* input );

	int32_t replay_ticks ( const world_replay& tape );

	replay_check replay_play ( const world_replay& tape, world& into, schedule& plan, jobs::pool* on );

	void replay_save ( const world_replay& tape, stock::list < uint8_t >& out );

	void replay_mark_put ( const replay_mark& one, stock::list < uint8_t >& out );

	bool replay_mark_take ( binary_reader& reader, replay_mark& out );

	void replay_piece ( uint32_t kind, const stock::list < uint8_t >& body, stock::list < uint8_t >& out );

	void replay_pieces_begin ( const world_replay& tape, stock::list < uint8_t >& out );

	void replay_pieces_put ( world_replay& tape, bool all, stock::list < uint8_t >& out );

	bool replay_pieces_read ( binary_reader& reader, world_replay& out );

	bool replay_load ( const uint8_t* bytes, int64_t size, world_replay& out );

	bool replay_read ( binary_reader& reader, world_replay& out );

}