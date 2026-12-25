#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/state/state.h"

#define AVC_KIND_INSIDE 32
#define AVC_KIND_PLAIN 25
#define AVC_STEP_BITS_MOST 24
#define AVC_STEP_KEPT_MOST 255
#define AVC_STEP_PLAIN 9

namespace films {

	const avc_square* avc_square_beside ( const avc_decoder& of, const avc_walk& in, int32_t side );

	bool avc_skip_ask ( const avc_decoder& of, avc_walk& in );

	bool avc_field_ask ( const avc_decoder& of, avc_walk& in );

	int32_t avc_kind_ask ( const avc_decoder& of, avc_walk& in );

	int32_t avc_kind_inside_ask ( avc_chances& from, int32_t first, int32_t start, int32_t apart );

	int32_t avc_kind_both_ask ( const avc_decoder& of, avc_walk& in );

	int32_t avc_part_ask ( const avc_decoder& of, avc_walk& in );

	bool avc_wide_ask ( const avc_decoder& of, avc_walk& in );

	int32_t avc_mode_ask ( const avc_decoder& of, avc_walk& in, int32_t usual );

	int32_t avc_chroma_mode_ask ( const avc_decoder& of, avc_walk& in );

	int32_t avc_pattern_ask ( const avc_decoder& of, avc_walk& in );

	bool avc_quant_ask ( const avc_decoder& of, avc_walk& in );

	int32_t avc_ref_ask ( const avc_decoder& of, avc_walk& in, int32_t list, int32_t part, int32_t count );

	bool avc_ref_past ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t x, int32_t y );

	avc_move avc_step_ask ( const avc_decoder& of, avc_walk& in, int32_t list, int32_t x, int32_t y );

	int32_t avc_step_part_ask ( avc_walk& in, int32_t first, int32_t around );

	int32_t avc_step_beside ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t x, int32_t y, int32_t part );

}