#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

#define HEVC_ESCAPE_MOST 28

namespace films {

	void hevc_chances_begin ( hevc_walk& in, int32_t set, int32_t quant );

	void hevc_chances_save ( const hevc_walk& in, hevc_saved& to );

	void hevc_chances_load ( hevc_walk& in, const hevc_saved& from );

	int32_t hevc_even_bins ( hevc_walk& in, int32_t count );

	int32_t hevc_even_run ( hevc_walk& in, int32_t most );

	int32_t hevc_even_golomb ( hevc_walk& in, int32_t order );

	bool hevc_split_ask ( const hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, int32_t depth );

	bool hevc_skip_ask ( const hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y );

	int32_t hevc_part_ask ( const hevc_decoder& of, hevc_walk& in );

	int32_t hevc_merge_ask ( hevc_walk& in );

	int32_t hevc_ref_ask ( hevc_walk& in, int32_t list );

	hevc_move hevc_step_ask ( hevc_walk& in );

	int32_t hevc_quant_ask ( hevc_walk& in );

	void hevc_chroma_ask ( const hevc_decoder& of, hevc_walk& in );

	int32_t hevc_cross_ask ( hevc_walk& in, int32_t which );

}