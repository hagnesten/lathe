#pragma once
#include "stock/essentials/integers/integers.h"
#include "films/vp9/state/state.h"

#define VP9_SCALE_FIXED 14
#define VP9_TAPS 8
#define VP9_TAPS_BEFORE 3
#define VP9_REACH 4

namespace films {

	struct vp9_sample {

		const uint16_t* plane = nullptr;
		int64_t stride = 0;
		int32_t last_across = 0;
		int32_t last_down = 0;
		int64_t across = 0;
		int64_t down = 0;
		int32_t step_across = 16;
		int32_t step_down = 16;
		int32_t wide = 0;
		int32_t high = 0;
		int32_t filter = 0;
		int32_t depth = 8;

	};

	bool vp9_scale_set ( const raw_picture& now, const raw_picture& from, vp9_scale& out );

	vp9_move vp9_shift_move ( const vp9_decoder& of, const vp9_tile& tile, int32_t plane, int32_t list, int32_t part );

	int32_t vp9_shift_mean ( int32_t sum, int32_t count );

	void vp9_shift_read ( vp9_tile& tile, const vp9_sample& by, uint16_t* to, int64_t stride );

	void vp9_shift_row ( const uint16_t* from, uint16_t* to, int32_t count, int32_t first, int32_t step, const int16_t ( &taps ) [ 16 ] [ 8 ], int32_t most );

	void vp9_shift_column ( const uint16_t* from, int64_t stride, uint16_t* to, int32_t count, const int16_t* taps, int32_t most );

	void vp9_shift ( vp9_decoder& of, vp9_tile& tile, int32_t plane, int32_t x, int32_t y, int32_t wide, int32_t high, int32_t part );

}