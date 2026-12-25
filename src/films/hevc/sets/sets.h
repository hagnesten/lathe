#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/avc/bits/bits.h"
#include "films/hevc/state/state.h"

#define HEVC_DEPTH_MOST 12
#define HEVC_OFFSET_MOST 12
#define HEVC_ORDER_BITS_MOST 16
#define HEVC_STEP_MOST 32768
#define HEVC_SUBS_MOST 7
#define HEVC_SUPPLY_MOST 32
#define HEVC_SHAPE_GIVEN 255

namespace films {

	bool hevc_rules_read ( hevc_decoder& of, avc_bits& from, stock::text& why );

	bool hevc_rules_frame ( hevc_rules& to, avc_bits& from );

	bool hevc_rules_units ( hevc_rules& to, avc_bits& from );

	bool hevc_rules_tools ( hevc_rules& to, avc_bits& from );

	bool hevc_rules_past ( hevc_rules& to, avc_bits& from );

	bool hevc_rules_more ( hevc_rules& to, avc_bits& from, stock::text& why );

	void hevc_profile_skip ( avc_bits& from, int32_t subs );

	void hevc_colors_read ( hevc_rules& to, avc_bits& from, int32_t subs );

	void hevc_timing_skip ( avc_bits& from, int32_t subs );

	void hevc_supply_skip ( avc_bits& from, int32_t count, bool parted );

	bool hevc_past_read ( const hevc_rules& rules, int32_t which, avc_bits& from, hevc_past_set& to );

	bool hevc_past_guess ( const hevc_past_set& source, avc_bits& from, hevc_past_set& to );

	bool hevc_past_add ( hevc_past_set& to, int32_t side, int32_t step, bool used );

	bool hevc_looks_read ( hevc_decoder& of, avc_bits& from, stock::text& why );

	bool hevc_looks_tiles ( hevc_looks& to, avc_bits& from );

	bool hevc_looks_more ( hevc_looks& to, avc_bits& from );

	int32_t hevc_width ( int32_t count );

}