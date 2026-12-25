#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

#define HEVC_SHIFT_SIDE 64
#define HEVC_SHIFT_BLOCK 4096
#define HEVC_SHIFT_ROOM 72

namespace films {

	struct hevc_view {

		const uint16_t* samples = nullptr;
		int32_t stride = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	void hevc_move_draw ( hevc_decoder& of, const hevc_task& task );

	void hevc_move_take ( const hevc_view& from, int32_t x, int32_t y, const hevc_move& part, int32_t wide, int32_t high, int32_t depth, bool luma, int16_t* out );

	void hevc_move_pass ( const uint16_t* from, int32_t stride, int32_t step, const int8_t* taps, int32_t count, int32_t shift, int32_t wide, int32_t high, int16_t* out );

	void hevc_move_second ( const int16_t* from, const int8_t* taps, int32_t count, int32_t wide, int32_t high, int16_t* out );

	void hevc_move_lone ( const int16_t* from, const hevc_weight& weight, int32_t bits, int32_t depth, int32_t wide, int32_t high, uint16_t* out, int32_t stride );

	void hevc_move_pair ( const int16_t* one, const int16_t* other, int32_t depth, int32_t wide, int32_t high, uint16_t* out, int32_t stride );

	void hevc_move_mixed ( const int16_t* one, const int16_t* other, const hevc_weight& first, const hevc_weight& second, int32_t bits, int32_t depth, int32_t wide, int32_t high, uint16_t* out, int32_t stride );

}