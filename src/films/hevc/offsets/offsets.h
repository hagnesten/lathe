#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

namespace films {

	void hevc_offsets_read ( const hevc_decoder& of, hevc_walk& in );

	void hevc_offset_told ( const hevc_decoder& of, hevc_walk& in, int32_t plane );

	void hevc_offsets_draw ( hevc_decoder& of, int32_t x, int32_t y );

	void hevc_offset_bands ( const hevc_decoder& of, const hevc_offset& from, int32_t plane, int32_t x, int32_t y, uint16_t* out );

	void hevc_offset_edges ( const hevc_decoder& of, const hevc_offset& from, int32_t plane, int32_t x, int32_t y, uint16_t* out );

	bool hevc_offset_open ( const hevc_decoder& of, int32_t x, int32_t y, int32_t to_x, int32_t to_y );

	void hevc_offset_keep ( const hevc_decoder& of, int32_t plane, int32_t x, int32_t y, uint16_t* out );

}