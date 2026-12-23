#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

#define AV1_WEIGHT_CLOSE 640
#define AV1_MOVE_BORDER 128
#define AV1_COPY_WAIT 4
#define AV1_COPY_WAIT_PIXELS 256
#define AV1_MOVE_LIMIT 16384

namespace films {

	bool av1_mode_new ( int32_t mode );

	int32_t av1_mode_part ( int32_t mode, int32_t list );

	void av1_move_plain ( const av1_decoder& of, av1_move& move );

	av1_move av1_move_global ( const av1_decoder& of, const av1_tile& tile, int32_t ref );

	void av1_stack_make ( const av1_decoder& of, av1_tile& tile );

	void av1_stack_row ( const av1_decoder& of, av1_tile& tile, int32_t down );

	void av1_stack_col ( const av1_decoder& of, av1_tile& tile, int32_t across );

	void av1_stack_point ( const av1_decoder& of, av1_tile& tile, int32_t down, int32_t across );

	void av1_stack_field ( const av1_decoder& of, av1_tile& tile );

	void av1_stack_field_point ( const av1_decoder& of, av1_tile& tile, int32_t down, int32_t across );

	void av1_stack_near ( const av1_decoder& of, av1_tile& tile, const av1_block& from, int32_t weight );

	void av1_stack_add ( av1_tile& tile, const av1_move* moves, int32_t weight );

	void av1_stack_sort ( av1_stack& stack, int32_t start, int32_t end );

	void av1_stack_more ( const av1_decoder& of, av1_tile& tile );

	void av1_stack_more_single ( const av1_decoder& of, av1_tile& tile, const av1_block& from );

	void av1_stack_more_pair ( const av1_decoder& of, const av1_tile& tile, const av1_block& from, av1_move ( &same ) [ 2 ] [ 2 ], int32_t ( &same_count ) [ 2 ], av1_move ( &other ) [ 2 ] [ 2 ], int32_t ( &other_count ) [ 2 ] );

	void av1_stack_finish ( const av1_decoder& of, av1_tile& tile, int32_t close, int32_t all, int32_t news );

	void av1_moves_set ( const av1_decoder& of, av1_tile& tile, int32_t which );

	bool av1_move_good ( const av1_decoder& of, const av1_tile& tile, int32_t row, int32_t col );

	int32_t av1_move_read ( const av1_decoder& of, av1_tile& tile, int32_t way );

	bool av1_overlaps ( const av1_decoder& of, const av1_tile& tile );

	void av1_samples_find ( const av1_decoder& of, av1_tile& tile );

	void av1_sample_add ( const av1_decoder& of, av1_tile& tile, int32_t down, int32_t across );

}