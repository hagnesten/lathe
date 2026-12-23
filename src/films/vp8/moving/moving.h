#pragma once
#include "stock/essentials/integers/integers.h"
#include "films/vp8/state/state.h"

#define VP8_MOVE_BITS 10
#define VP8_MOVE_EDGE 128
#define VP8_NEAR_KINDS 5

namespace films {

	struct vp8_bounds {

		int32_t top = 0;
		int32_t bottom = 0;
		int32_t left = 0;
		int32_t right = 0;

		vp8_move hold ( const vp8_move& from ) const;

	};

	struct vp8_near {

		vp8_move nearest;
		vp8_move near;
		vp8_move best;
		uint8_t odds [ MOTION_WAYS ] = { };

	};

	extern const uint8_t vp8_near_odds [ VP8_NEAR_KINDS ] [ 3 ];

	void vp8_square_move ( vp8_decoder& of, int32_t x, int32_t y, vp8_square& out );

	vp8_near vp8_near_find ( const vp8_decoder& of, int32_t x, int32_t y, vp8_source from );

	void vp8_pieces_read ( vp8_decoder& of, int32_t x, int32_t y, const vp8_move& best, vp8_square& out );

	const uint8_t* vp8_piece_odds ( const vp8_move& left, const vp8_move& above );

	vp8_move vp8_move_read ( vp8_decoder& of, const vp8_move& from );

	int32_t vp8_change_read ( image::webp_odds& in, const uint8_t* odds );

}