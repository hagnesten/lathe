#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "stock/strings/text/text.h"
#include "world/binary/binary.h"
#include "world/world/world.h"

#define REELS_STRETCH 64
#define REELS_GAP 4
#define REELS_STATE_MOST 268435456
#define REELS_PARTS_MOST 1048576
#define REELS_BESIDE 0x6265736964650000ull

namespace world {

	struct reel_state {

		stock::list < uint8_t > bytes;
		stock::list < binary_part > parts;

	};

	struct reel_stretch {

		stock::list < int64_t > ticks;
		stock::list < uint8_t > steps;
		int32_t size = 0;
		bool packed = false;

	};

	struct reel {

		stock::text name;
		stock::list < uint8_t > types;
		stock::list < reel_stretch > stretches;
		reel_state last;

	};

	struct reel_view {

		int32_t stretch = -1;
		int32_t step = -1;
		int32_t at = 0;
		stock::list < uint8_t > steps;
		reel_state state;

	};

	void reel_start ( reel& of, const char* name, const world& from );

	bool reel_add ( reel& of, const world& from, int64_t tick, const stock::list < uint8_t >& beside );

	bool reel_cut ( reel& of, int64_t tick );

	void reel_forget ( reel& of, reel_view& view, int64_t tick );

	int32_t reel_count ( const reel& of );

	int64_t reel_tick ( const reel& of, int32_t index );

	int32_t reel_find ( const reel& of, int64_t tick );

	bool reel_seek ( const reel& of, reel_view& view, int32_t index );

	void reel_world ( const reel& of, const reel_view& view, stock::list < uint8_t >& out );

	void reel_beside ( const reel_view& view, stock::list < uint8_t >& out );

	bool reel_pack ( reel_stretch& one );

	void reel_stretch_put ( const reel_stretch& one, stock::list < uint8_t >& out );

	bool reel_stretch_take ( binary_reader& reader, reel_stretch& out );

	bool reel_follow ( reel& of, reel_stretch& next );

	void reel_put ( const reel& of, stock::list < uint8_t >& out );

	bool reel_take ( binary_reader& reader, reel& out );

	void reel_step_write ( const reel_state& old, const reel_state& now, stock::pack_writer& out );

	bool reel_step_read ( stock::pack_reader& in, const reel_state& old, reel_state& out );

	void reel_part_write ( const uint8_t* old, int32_t old_size, const uint8_t* now, int32_t size, stock::pack_writer& out );

	bool reel_part_read ( stock::pack_reader& in, const uint8_t* old, int32_t old_size, int32_t size, stock::list < uint8_t >& out );

	const uint8_t* reel_part ( const reel_state& of, int32_t index, int32_t& size );

	int32_t reel_source ( const reel_state& old, uint64_t key, int32_t guess );

}