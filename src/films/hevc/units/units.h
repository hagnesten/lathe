#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

#define HEVC_CHROMA_AS_LUMA 4
#define HEVC_DELTA_MOST 26
#define HEVC_MODE_DOWN 26
#define HEVC_MODE_ACROSS 10
#define HEVC_MODE_EVEN 1
#define HEVC_MODE_LAST 34

namespace films {

	struct hevc_box {

		int32_t x = 0;
		int32_t y = 0;
		int32_t wide = 0;
		int32_t high = 0;

	};

	struct hevc_coded {

		int32_t luma = 0;
		int32_t chroma [ 2 ] = { };

	};

	void hevc_tree_walk ( hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, int32_t size, int32_t depth );

	void hevc_unit_walk ( hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, int32_t size, int32_t depth );

	void hevc_unit_inside ( hevc_decoder& of, hevc_walk& in );

	void hevc_unit_moved ( hevc_decoder& of, hevc_walk& in, bool skipped, bool& merged );

	void hevc_unit_plain ( hevc_decoder& of, hevc_walk& in );

	void hevc_unit_mark ( hevc_decoder& of, const hevc_walk& in, int32_t depth, uint8_t marks );

	void hevc_edges_mark ( hevc_decoder& of, const hevc_box& at, uint8_t left, uint8_t top );

	int32_t hevc_parts_make ( int32_t kind, const hevc_walk& in, hevc_box* out );

	void hevc_part_walk ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, int32_t index, bool skipped, bool& merged );

	void hevc_part_told ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, int32_t index, hevc_motion& out );

	int32_t hevc_mode_told ( const hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y, bool likely );

	int32_t hevc_mode_beside ( const hevc_spot* from );

	int32_t hevc_mode_chroma ( const hevc_decoder& of, int32_t told, int32_t luma );

	void hevc_turn_walk ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, const hevc_box& base, int32_t size, int32_t depth, int32_t block, const hevc_coded& before );

	void hevc_turn_coded ( const hevc_decoder& of, hevc_walk& in, int32_t size, int32_t depth, bool split, const hevc_coded& before, hevc_coded& to );

	void hevc_turn_unit ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, const hevc_box& base, int32_t size, int32_t block, const hevc_coded& coded );

	void hevc_turn_chroma ( hevc_decoder& of, hevc_walk& in, const hevc_box& at, int32_t size, int32_t part, const hevc_coded& coded, bool crossed );

	void hevc_quant_begin ( const hevc_decoder& of, hevc_walk& in, int32_t x, int32_t y );

	void hevc_quant_settle ( const hevc_decoder& of, hevc_walk& in );

	int32_t hevc_quant_chroma ( const hevc_decoder& of, const hevc_walk& in, int32_t plane );

	hevc_task& hevc_task_add ( hevc_decoder& of, hevc_walk& in, hevc_work work, int32_t x, int32_t y );

	void hevc_task_inside ( hevc_decoder& of, hevc_walk& in, int32_t plane, int32_t x, int32_t y, int32_t size, int32_t mode );

}