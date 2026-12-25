#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/avc/bits/bits.h"
#include "films/avc/state/state.h"

#define AVC_UNIT_FRESH 5
#define AVC_WEIGHT_BITS_MOST 7
#define AVC_SMOOTH_MOST 6

namespace films {

	bool avc_head_read ( const avc_decoder& of, int32_t unit, int32_t keep, avc_bits& from, avc_head& out, stock::text& why );

	void avc_head_place ( const avc_rules& rules, const avc_looks& look, avc_bits& from, avc_head& out );

	bool avc_head_orders ( avc_bits& from, avc_head& out );

	bool avc_head_weights ( const avc_rules& rules, avc_bits& from, avc_head& out );

	bool avc_head_marks ( avc_bits& from, avc_head& out );

	bool avc_head_smooth ( const avc_rules& rules, const avc_looks& look, avc_bits& from, avc_head& out );

	bool avc_head_apart ( const avc_head& a, const avc_head& b );

}