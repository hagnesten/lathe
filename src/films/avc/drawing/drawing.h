#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/guessing/guessing.h"
#include "films/avc/shifting/shifting.h"
#include "films/avc/state/state.h"

namespace films {

	struct avc_page {

		uint16_t* at = nullptr;
		int32_t stride = 0;
		int32_t wide = 0;
		int32_t high = 0;
		int32_t most = 0;

	};

	void avc_walk_set ( const avc_decoder& of, avc_walk& in, int32_t x, int32_t y );

	avc_page avc_page_at ( avc_decoder& of, const avc_walk& in, int32_t plane );

	avc_sheet avc_sheet_at ( const avc_decoder& of, const avc_source& source, int32_t plane );

	void avc_square_draw ( avc_decoder& of, int32_t x, int32_t y );

	void avc_square_mend ( avc_decoder& of, const avc_walk& in, int32_t plane );

	void avc_plain_draw ( avc_decoder& of, const avc_walk& in, int32_t plane );

	int32_t* avc_values_at ( avc_decoder& of, const avc_walk& in, int32_t plane );

	int32_t avc_plane_quant ( const avc_decoder& of, const avc_square& square, int32_t plane );

	void avc_luma_draw ( avc_decoder& of, const avc_walk& in, int32_t plane );

	void avc_luma_blocks ( avc_decoder& of, const avc_walk& in, int32_t plane, const avc_page& page, int32_t* values );

	void avc_luma_wide ( avc_decoder& of, const avc_walk& in, int32_t plane, const avc_page& page, int32_t* values );

	void avc_colors_draw ( avc_decoder& of, const avc_walk& in, int32_t plane );

	void avc_colors_guess ( const avc_decoder& of, const avc_walk& in, const avc_page& page );

	void avc_block_add ( const avc_page& page, int32_t x, int32_t y, int32_t* values, int32_t side );

	void avc_block_chain ( const avc_page& page, int32_t x, int32_t y, const int32_t* values, bool down );

	void avc_values_run ( int32_t* values, int32_t side, bool down );

	bool avc_values_any ( const int32_t* values, int32_t count );

	bool avc_spot_open ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y );

	bool avc_left_open ( const avc_decoder& of, const avc_walk& in, int32_t from, int32_t to );

	avc_sides avc_block_open ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y, int32_t side );

	bool avc_mode_open ( int32_t mode, const avc_sides& open );

	bool avc_modes_open ( const avc_decoder& of, const avc_walk& in );

	void avc_whole_guess ( const avc_decoder& of, const avc_walk& in, const avc_page& page, int32_t mode );

	void avc_moves_draw ( avc_decoder& of, const avc_walk& in );

	bool avc_moves_same ( const avc_square& square, int32_t x, int32_t y, int32_t side );

	void avc_part_draw ( avc_decoder& of, const avc_walk& in, int32_t x, int32_t y, int32_t side );

	avc_blend avc_part_blend ( const avc_decoder& of, const avc_walk& in, const int32_t* refs, int32_t plane );

	void avc_part_take ( const avc_decoder& of, const avc_walk& in, const avc_source& source, const avc_move& move, int32_t plane, int32_t x, int32_t y, int32_t side, uint16_t* out );

}