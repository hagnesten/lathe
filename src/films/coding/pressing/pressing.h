#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/coding/tokens/tokens.h"
#include "films/coding/waves/waves.h"
#include "films/frame/frame.h"
#include "jobs/pool/pool.h"

#define PRESSING_TILE 256
#define PRESSING_HEAD 2
#define PRESSING_OPAQUE 1u
#define PRESSING_DEAD 0.36

namespace films {

	struct press_tile {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct press_scratch {

		token_tables tables;
		stock::list < int64_t > places;
		int32_t steps [ TOKENS_SETS ] [ WAVES_BLOCK ] = { };

	};

	int32_t press_set ( int32_t plane );

	int32_t press_across ( int32_t side );

	press_tile press_tile_at ( const frame_shape& shape, int32_t plane, int32_t across, int32_t down );

	void press_block_read ( const frame_plane& from, int32_t x, int32_t y, uint8_t* out );

	void press_tile_split ( const frame& from, int32_t across, int32_t down, const int32_t ( &steps ) [ TOKENS_SETS ] [ WAVES_BLOCK ], token_list& out );

	void press_frame ( const frame& from, int32_t quality, jobs::pool& on, stock::list < uint8_t >& out );

	bool press_tile_join ( const press_scratch& by, const uint8_t* bytes, int64_t size, int32_t across, int32_t down, frame& into );

	bool press_block_join ( token_reader& from, int32_t set, const int32_t* steps, int32_t& last, uint8_t* to, int64_t stride );

	bool unpress_frame ( const uint8_t* bytes, int64_t size, press_scratch& by, jobs::pool& on, frame& into, stock::text& why );

}