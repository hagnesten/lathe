#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/bits/bits.h"
#include "films/hevc/state/state.h"

namespace films {

	void hevc_slice_walk ( hevc_decoder& of, int32_t which, const avc_bits& bits );

	void hevc_tree_begin ( hevc_decoder& of, hevc_walk& in, bool first );

	void hevc_tree_end ( hevc_decoder& of, hevc_walk& in );

	int32_t hevc_slice_address ( const hevc_decoder& of, int32_t which );

	int32_t hevc_slice_set ( const hevc_head& of );

	void hevc_walk_reopen ( hevc_walk& in );

}