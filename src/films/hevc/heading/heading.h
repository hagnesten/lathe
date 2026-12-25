#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/avc/bits/bits.h"
#include "films/hevc/state/state.h"

#define HEVC_CYCLES_MOST 16777216
#define HEVC_HEAD_MORE_MOST 256
#define HEVC_KIND_BROKEN_FIRST 16
#define HEVC_KIND_BROKEN_LAST 18
#define HEVC_KIND_FRESH_FIRST 19
#define HEVC_KIND_FRESH_LAST 20
#define HEVC_KIND_START_LAST 23
#define HEVC_KIND_LEADING_FIRST 6
#define HEVC_KIND_LOST_FIRST 8
#define HEVC_KIND_LEADING_LAST 9
#define HEVC_WEIGHT_BITS_MOST 7

namespace films {

	bool hevc_kind_starts ( int32_t type );

	bool hevc_kind_fresh ( int32_t type );

	bool hevc_kind_lost ( int32_t type );

	bool hevc_kind_steady ( int32_t type );

	bool hevc_head_read ( const hevc_decoder& of, int32_t type, int32_t layer, avc_bits& from, hevc_head& to, stock::text& why );

	bool hevc_head_slice ( const hevc_rules& rules, const hevc_looks& look, avc_bits& from, hevc_head& to );

	bool hevc_head_past ( const hevc_rules& rules, avc_bits& from, hevc_head& to );

	bool hevc_head_lists ( const hevc_rules& rules, const hevc_looks& look, avc_bits& from, hevc_head& to );

	bool hevc_head_weights ( const hevc_rules& rules, avc_bits& from, hevc_head& to );

	bool hevc_head_end ( const hevc_looks& look, avc_bits& from );

	int32_t hevc_past_used ( const hevc_head& of );

}