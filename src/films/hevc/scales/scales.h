#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/bits/bits.h"
#include "films/hevc/state/state.h"

#define HEVC_FLAT_SCALE 16

namespace films {

	void hevc_scales_usual ( hevc_scales& to );

	void hevc_scale_usual ( hevc_scales& to, int32_t size, int32_t matrix );

	bool hevc_scales_read ( hevc_scales& to, avc_bits& from );

	bool hevc_scale_read ( hevc_scales& to, int32_t size, int32_t matrix, avc_bits& from );

	void hevc_weights_make ( hevc_decoder& of );

	const uint8_t* hevc_weights_at ( const hevc_decoder& of, int32_t matrix, int32_t size );

}