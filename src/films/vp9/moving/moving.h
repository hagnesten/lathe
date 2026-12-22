#pragma once
#include "stock/essentials/integers/integers.h"
#include "films/vp9/state/state.h"

#define VP9_MOVE_BORDER 128
#define VP9_MOVE_FAR 1248
#define VP9_MOVE_LARGE 8

namespace films {

	const vp9_block* vp9_near_block ( const vp9_decoder& of, const vp9_tile& tile, int32_t down, int32_t across );

	bool vp9_move_same ( const vp9_move& a, const vp9_move& b );

	vp9_move vp9_move_clamp ( const vp9_decoder& of, const vp9_tile& tile, vp9_move move, int32_t border );

	bool vp9_move_small ( const vp9_move& move );

	void vp9_move_add ( vp9_tile& tile, const vp9_move& move );

	void vp9_move_add_same ( vp9_tile& tile, const vp9_block& from, int32_t ref );

	void vp9_move_add_other ( const vp9_decoder& of, vp9_tile& tile, const vp9_block& from, int32_t ref );

	void vp9_moves_find ( const vp9_decoder& of, vp9_tile& tile, int32_t ref, int32_t part );

	void vp9_moves_best ( const vp9_decoder& of, vp9_tile& tile, int32_t list );

	void vp9_moves_part ( const vp9_decoder& of, vp9_tile& tile, int32_t part, int32_t list );

	void vp9_move_read ( vp9_decoder& of, vp9_tile& tile, int32_t list, vp9_move& out );

	int32_t vp9_move_part_read ( vp9_decoder& of, vp9_tile& tile, int32_t way, bool fine );

}