#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

#define AV1_SCALE_PLACES 14
#define AV1_TAPS 8
#define AV1_TAPS_BEFORE 3
#define AV1_STEP_WHOLE 1024

namespace films {

	struct av1_sample {

		const uint16_t* plane = nullptr;
		int64_t stride = 0;
		int32_t last_x = 0;
		int32_t last_y = 0;
		int64_t x = 0;
		int64_t y = 0;
		int32_t step_x = AV1_STEP_WHOLE;
		int32_t step_y = AV1_STEP_WHOLE;
		int32_t wide = 0;
		int32_t high = 0;
		int32_t filter_x = 0;
		int32_t filter_y = 0;
		int32_t round_first = 3;
		int32_t round_second = 11;

	};

	struct av1_region {

		int32_t plane = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t wide = 0;
		int32_t high = 0;

	};

	void av1_scale_set ( const av1_head& head, const raw_picture& from, av1_scale& out );

	void av1_sample_row ( const uint16_t* from, int16_t* to, int32_t count, int32_t first, int32_t step, const int16_t ( &taps ) [ 16 ] [ 8 ], int32_t shift );

	void av1_sample_column ( const int16_t* from, int16_t* to, int32_t count, const int16_t* taps, int32_t shift );

	void av1_sample_read ( av1_tile& tile, const av1_sample& by, int16_t* to );

	av1_sample av1_sample_of ( const av1_decoder& of, const av1_tile& tile, const av1_region& at, const av1_block& like, int32_t list, bool pair );

	void av1_sample_bend ( av1_tile& tile, const av1_sample& by, const av1_warp& warp, const av1_region& at, int32_t across, int32_t down, int16_t* to );

	void av1_move_block ( av1_decoder& of, av1_tile& tile );

	bool av1_move_split ( const av1_decoder& of, const av1_tile& tile, int32_t row, int32_t col );

	void av1_move_still ( av1_decoder& of, av1_tile& tile, int32_t plane );

	void av1_move_region ( av1_decoder& of, av1_tile& tile, const av1_region& at, const av1_block& like );

	void av1_move_join ( const av1_decoder& of, av1_tile& tile, const av1_region& at, uint16_t* to, int64_t stride );

	void av1_move_distance ( const av1_decoder& of, const av1_block& now, int32_t ( &weights ) [ 2 ] );

	void av1_move_overlap ( av1_decoder& of, av1_tile& tile, const av1_region& at );

	void av1_move_overlap_with ( av1_decoder& of, av1_tile& tile, const av1_region& at, const av1_block& like, bool above );

}