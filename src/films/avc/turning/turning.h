#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/state/state.h"

#define AVC_VALUE_MOST ( 1 << 22 )

namespace films {

	extern const uint8_t avc_steps_4 [ 6 ] [ 3 ];

	extern const uint8_t avc_steps_8 [ 6 ] [ 6 ];

	void avc_turns_make ( avc_decoder& of );

	int32_t avc_scaled ( int32_t value, int32_t scale, int32_t shift, int32_t whole );

	void avc_scale_small ( int32_t* values, const int32_t* scales, int32_t quant, int32_t from );

	void avc_scale_wide ( int32_t* values, const int32_t* scales, int32_t quant );

	void avc_middles_luma ( int32_t* values, int32_t scale, int32_t quant );

	void avc_middles_small ( int32_t* values, int32_t scale, int32_t quant );

	void avc_middles_tall ( int32_t* values, int32_t scale, int32_t quant );

	void avc_turn_small ( int32_t* values );

	void avc_turn_wide_line ( int32_t* at, int32_t step );

	void avc_turn_wide ( int32_t* values );

	void avc_values_add ( uint16_t* to, int32_t stride, const int32_t* values, int32_t side, int32_t most );

}