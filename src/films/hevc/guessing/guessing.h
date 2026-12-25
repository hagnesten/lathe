#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"
#include "films/hevc/units/units.h"

#define HEVC_MERGES_MOST 6

namespace films {

	void hevc_merge_guess ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, int32_t which, hevc_motion& out );

	int32_t hevc_merge_beside ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, hevc_motion* out );

	int32_t hevc_merge_mix ( const hevc_walk& in, hevc_motion* list, int32_t count );

	const hevc_motion* hevc_merge_near ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, int32_t x, int32_t y );

	const hevc_motion* hevc_motion_open ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, int32_t x, int32_t y );

	bool hevc_motion_same ( const hevc_motion* one, const hevc_motion* other );

	hevc_move hevc_move_guess ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t index, int32_t list, int32_t ref, int32_t which );

	bool hevc_move_near ( const hevc_walk& in, const hevc_motion* from, int32_t list, int32_t ref, hevc_move& out );

	bool hevc_move_far ( const hevc_decoder& of, const hevc_walk& in, const hevc_motion* from, int32_t list, int32_t ref, hevc_move& out );

	hevc_move hevc_move_scale ( const hevc_move& from, int32_t span, int32_t wanted );

	bool hevc_move_past ( const hevc_decoder& of, const hevc_walk& in, const hevc_box& at, int32_t list, int32_t ref, hevc_move& out );

	bool hevc_move_beside ( const hevc_decoder& of, const hevc_walk& in, int32_t x, int32_t y, int32_t list, int32_t ref, hevc_move& out );

	int32_t hevc_span ( int32_t from, int32_t to );

}