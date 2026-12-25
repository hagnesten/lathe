#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

namespace films {

	void hevc_planes_make ( const hevc_decoder& of, hevc_picture& to );

	int32_t hevc_order_make ( hevc_decoder& of, const hevc_head& head );

	int32_t hevc_slot_take ( hevc_decoder& of );

	int32_t hevc_kept_find ( const hevc_decoder& of, int32_t order, int32_t mask, bool near_only );

	int32_t hevc_kept_guess ( hevc_decoder& of, int32_t order, bool far );

	int32_t hevc_kept_latest ( const hevc_decoder& of );

	void hevc_kept_settle ( hevc_decoder& of, const hevc_head& head, int32_t order );

	void hevc_kept_forget ( hevc_decoder& of );

	void hevc_lists_make ( hevc_decoder& of, hevc_slice& to );

}