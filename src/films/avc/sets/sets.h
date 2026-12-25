#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/avc/bits/bits.h"
#include "films/avc/state/state.h"

#define AVC_DEPTH_MOST 14
#define AVC_FLAT_SCALE 16
#define AVC_KEPT_MOST 16
#define AVC_NUMBER_BITS_MOST 16
#define AVC_OFFSET_MOST 12
#define AVC_SHAPE_GIVEN 255
#define AVC_UNITS_MOST 557056
#define AVC_WIDE_LISTS 6

namespace films {

	bool avc_rules_read ( avc_decoder& of, avc_bits& from, stock::text& why );

	bool avc_rules_full ( int32_t profile );

	bool avc_rules_frame ( avc_rules& to, avc_bits& from );

	void avc_colors_read ( avc_rules& to, avc_bits& from );

	bool avc_looks_read ( avc_decoder& of, avc_bits& from, stock::text& why );

	bool avc_groups_read ( avc_looks& to, avc_bits& from );

	void avc_listing_read ( avc_listing& to, avc_bits& from, int32_t count );

	void avc_list_read ( uint8_t* to, int32_t size, avc_list& kind, avc_bits& from );

	void avc_listing_settle ( const avc_listing& from, const avc_scales* before, avc_scales& to );

	const uint8_t* avc_list_usual ( int32_t which );

	uint8_t* avc_list_place ( avc_scales& in, int32_t which );

	void avc_groups_make ( avc_decoder& of, const avc_head& head );

	void avc_groups_box ( stock::list < uint8_t >& to, int32_t across, int32_t down, int32_t turned, int32_t count );

}