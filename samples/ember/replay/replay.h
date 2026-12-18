#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "samples/ember/arena/arena.h"

#define REPLAY_MAGIC 0x52424D45u
#define REPLAY_VERSION 1u
#define REPLAY_HEAD 28
#define REPLAY_AFTER_OVER 150

namespace ember {

	struct replay {

		uint64_t seed = 0;
		stock::list < arena_input > inputs;
		uint64_t hash = 0;

	};

	void replay_write ( const replay& from, stock::list < uint8_t >& out );

	bool replay_read ( const uint8_t* bytes, int32_t size, replay& out );

	uint64_t replay_run ( const replay& from, arena& state );

	bool replay_record_pilot ( uint64_t seed, int32_t ticks_most, replay& out );

}