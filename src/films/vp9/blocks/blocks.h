#pragma once
#include "stock/essentials/integers/integers.h"
#include "films/vp9/state/state.h"

namespace films {

	void vp9_square_read ( vp9_decoder& of, vp9_tile& tile, int32_t row, int32_t col, int32_t size );

	void vp9_block_read ( vp9_decoder& of, vp9_tile& tile, int32_t row, int32_t col, int32_t size );

	void vp9_block_intra ( vp9_decoder& of, vp9_tile& tile );

	void vp9_block_inter ( vp9_decoder& of, vp9_tile& tile );

	void vp9_block_segment ( vp9_decoder& of, vp9_tile& tile );

	void vp9_block_skip ( vp9_decoder& of, vp9_tile& tile );

	void vp9_block_tx ( vp9_decoder& of, vp9_tile& tile, bool pick );

	bool vp9_block_is_inter ( vp9_decoder& of, vp9_tile& tile );

	void vp9_block_parts ( vp9_decoder& of, vp9_tile& tile );

	void vp9_block_refs ( vp9_decoder& of, vp9_tile& tile );

	int32_t vp9_context_mode ( const vp9_decoder& of, const vp9_tile& tile );

	int32_t vp9_context_pair ( const vp9_decoder& of, const vp9_tile& tile );

	int32_t vp9_context_first ( const vp9_tile& tile );

	int32_t vp9_context_second ( const vp9_tile& tile );

	void vp9_block_moves ( vp9_decoder& of, vp9_tile& tile );

	int32_t vp9_block_way ( vp9_decoder& of, vp9_tile& tile );

	void vp9_block_fill ( vp9_decoder& of, vp9_tile& tile );

	void vp9_plane_fill ( vp9_decoder& of, vp9_tile& tile, int32_t plane, int32_t& found );

}