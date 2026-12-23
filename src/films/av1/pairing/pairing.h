#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

namespace films {

	void av1_pair_read ( av1_decoder& of, av1_tile& tile );

	int32_t av1_refs_near ( const av1_tile& tile, uint32_t refs );

	int32_t av1_refs_weigh ( const av1_tile& tile, uint32_t first, uint32_t second );

	void av1_refs_read ( const av1_decoder& of, av1_tile& tile );

	int32_t av1_ref_read ( av1_tile& tile );

	int32_t av1_ref_read_first ( av1_tile& tile );

	int32_t av1_ref_read_back ( av1_tile& tile );

	void av1_refs_read_one_way ( av1_tile& tile );

	int32_t av1_near_paired ( const av1_tile& tile );

	int32_t av1_near_way ( const av1_tile& tile );

	int32_t av1_mode_read ( const av1_decoder& of, av1_tile& tile );

	int32_t av1_which_read ( av1_tile& tile );

	void av1_blend_read ( const av1_decoder& of, av1_tile& tile );

	void av1_motion_read ( const av1_decoder& of, av1_tile& tile );

	void av1_pair_kind_read ( const av1_decoder& of, av1_tile& tile );

	void av1_filters_read ( const av1_decoder& of, av1_tile& tile );

	inline bool av1_ref_back ( int32_t ref ) {

		return ref >= AV1_BACK;

	}

	inline bool av1_wedges ( int32_t size ) {

		return ( size >= AV1_BLOCK_8X8 && size <= AV1_BLOCK_32X32 ) || size == 18 || size == 19;

	}

}