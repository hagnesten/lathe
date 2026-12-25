#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

namespace films {

	void hevc_tree_draw ( hevc_decoder& of, int32_t x, int32_t y );

	void hevc_tree_lost ( hevc_decoder& of, int32_t x, int32_t y );

	void hevc_plain_draw ( hevc_decoder& of, const hevc_task& task );

	void hevc_change_draw ( hevc_decoder& of, const hevc_task& task, int32_t* luma );

}