#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

#define AV1_SPLIT_NONE 0
#define AV1_SPLIT_ACROSS 1
#define AV1_SPLIT_DOWN 2
#define AV1_SPLIT_FOUR 3
#define AV1_STEP_ESCAPE 3
#define AV1_LEAF_DEPTH 2

namespace films {

	void av1_tile_open ( const av1_decoder& of, av1_tile& tile, const uint8_t* bytes, int64_t size, int32_t index );

	void av1_tile_run ( av1_decoder& of, av1_tile& tile );

	void av1_done_clear ( const av1_decoder& of, av1_tile& tile, int32_t row, int32_t col );

	void av1_mend_square ( av1_decoder& of, av1_tile& tile, int32_t row, int32_t col );

	void av1_mend_read ( const av1_decoder& of, av1_tile& tile, int32_t plane, av1_mend& to );

	void av1_part ( av1_decoder& of, av1_tile& tile, int32_t row, int32_t col, int32_t size );

	int32_t av1_part_read ( const av1_decoder& of, av1_tile& tile, int32_t row, int32_t col, int32_t size );

	void av1_block_run ( av1_decoder& of, av1_tile& tile, int32_t row, int32_t col, int32_t size );

	void av1_block_keep ( av1_decoder& of, av1_tile& tile );

	void av1_levels_clear ( const av1_decoder& of, av1_tile& tile );

	void av1_skip_read ( const av1_decoder& of, av1_tile& tile );

	int32_t av1_segment_read ( const av1_decoder& of, av1_tile& tile );

	void av1_segment_set ( const av1_decoder& of, av1_tile& tile, bool early );

	void av1_dering_read ( av1_decoder& of, av1_tile& tile );

	int32_t av1_step_read ( av1_tile& tile, uint16_t* chances );

	void av1_steps_read ( const av1_decoder& of, av1_tile& tile );

	void av1_quants_set ( const av1_decoder& of, av1_tile& tile );

	void av1_sizes_read ( const av1_decoder& of, av1_tile& tile );

	void av1_sizes_split ( const av1_decoder& of, av1_tile& tile, int32_t row, int32_t col, int32_t tx, int32_t depth );

	void av1_sizes_keep ( av1_tile& tile, int32_t row, int32_t col, int32_t wide, int32_t high, int32_t across, int32_t down );

	inline constexpr uint8_t av1_tx_depths [ 22 ] = { 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4, 4, 4, 2, 2, 3, 3, 4, 4 };

}