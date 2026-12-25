#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

namespace films {

	struct hevc_edge {

		int32_t strength = 0;
		int32_t quant = 0;
		int32_t raise_b = 0;
		int32_t raise_t = 0;
		bool keep_before = false;
		bool keep_after = false;

	};

	void hevc_smooth_row ( hevc_decoder& of, int32_t row, bool lying );

	hevc_edge hevc_edge_at ( const hevc_decoder& of, int32_t x, int32_t y, bool lying );

	bool hevc_motion_apart ( const hevc_decoder& of, int32_t one, int32_t other, const hevc_slice& first, const hevc_slice& second );

	bool hevc_move_apart ( const hevc_move& one, const hevc_move& other );

	void hevc_smooth_luma ( hevc_decoder& of, int32_t x, int32_t y, bool lying, const hevc_edge& edge );

	void hevc_smooth_chroma ( hevc_decoder& of, int32_t x, int32_t y, bool lying, const hevc_edge& edge );

	void hevc_line_strong ( uint16_t* at, int32_t step, int32_t limit, const hevc_edge& edge );

	void hevc_line_weak ( uint16_t* at, int32_t step, int32_t limit, bool more_before, bool more_after, int32_t most, const hevc_edge& edge );

}