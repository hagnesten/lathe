#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

#define AV1_SPAN_MOST 31
#define AV1_REACH_ACROSS 8
#define AV1_MOVE_MOST 16383
#define AV1_MOVE_KEPT 4095

namespace films {

	av1_move av1_move_stretch ( const av1_move& move, int32_t over, int32_t span );

	void av1_field_make ( av1_decoder& of );

	bool av1_field_add ( av1_decoder& of, int32_t ref, int32_t way );

	int32_t av1_field_step ( int32_t move );

	void av1_past_keep ( av1_decoder& of );

}