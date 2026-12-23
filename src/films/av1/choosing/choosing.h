#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

#define AV1_TILT_MOST 3
#define AV1_PALETTE_NEAR 16

namespace films {

	void av1_choose_key ( av1_decoder& of, av1_tile& tile );

	void av1_choose ( av1_decoder& of, av1_tile& tile );

	void av1_choose_still ( const av1_decoder& of, av1_tile& tile, bool key );

	int32_t av1_tilt_read ( av1_tile& tile, int32_t mode );

	bool av1_shares ( const av1_decoder& of, const av1_tile& tile );

	void av1_share_read ( av1_tile& tile );

	void av1_palettes_read ( const av1_decoder& of, av1_tile& tile );

	int32_t av1_palette_near ( const av1_tile& tile, int32_t kind, uint16_t* out );

	void av1_palette_read ( const av1_decoder& of, av1_tile& tile, int32_t kind, int32_t count );

	void av1_palette_read_last ( const av1_decoder& of, av1_tile& tile, int32_t count );

	void av1_palette_map ( const av1_decoder& of, av1_tile& tile );

	void av1_palette_map_read ( av1_tile& tile, int32_t kind, int32_t wide, int32_t high, int32_t seen_wide, int32_t seen_high );

	int32_t av1_palette_order ( const uint8_t* at, bool up, bool back, uint8_t* order );

	inline constexpr uint8_t av1_mode_groups [ 13 ] = { 0, 1, 2, 3, 4, 4, 4, 4, 3, 0, 1, 2, 0 };

	inline constexpr int8_t av1_palette_contexts [ 9 ] = { 0, 0, 0, 0, 0, 4, 3, 2, 1 };

}