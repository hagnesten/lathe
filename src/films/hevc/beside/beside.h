#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/hevc/state/state.h"

namespace films {

	inline hevc_spot& hevc_spot_at ( hevc_decoder& of, int32_t x, int32_t y ) {

		return of.spots [ ( y >> 2 ) * of.across + ( x >> 2 ) ];

	}

	inline const hevc_spot& hevc_spot_at ( const hevc_decoder& of, int32_t x, int32_t y ) {

		return of.spots [ ( y >> 2 ) * of.across + ( x >> 2 ) ];

	}

	inline int32_t hevc_tree_at ( const hevc_decoder& of, int32_t x, int32_t y ) {

		return ( y >> of.now.unit ) * of.now.across + ( x >> of.now.unit );

	}

	inline int32_t hevc_turn_at ( const hevc_decoder& of, int32_t x, int32_t y ) {

		return of.turns [ ( y >> of.now.turn_small ) * of.turns_across + ( x >> of.now.turn_small ) ];

	}

	bool hevc_beside_open ( const hevc_decoder& of, int32_t x, int32_t y, int32_t to_x, int32_t to_y );

	const hevc_spot* hevc_beside_left ( const hevc_decoder& of, const hevc_walk& in, int32_t x, int32_t y );

	const hevc_spot* hevc_beside_above ( const hevc_decoder& of, const hevc_walk& in, int32_t x, int32_t y );

	bool hevc_tiles_make ( hevc_decoder& of );

	void hevc_turns_make ( hevc_decoder& of );

}