#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

namespace films {

	struct av1_guess_place {

		uint16_t* to = nullptr;
		int64_t stride = 0;
		int32_t plane = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t wide_log = 0;
		int32_t high_log = 0;
		bool left = false;
		bool above = false;
		bool more_right = false;
		bool more_down = false;
		int32_t mode = 0;
		int32_t depth = 8;
		int32_t last_x = 0;
		int32_t last_y = 0;

	};

	void av1_guess ( const av1_decoder& of, av1_tile& tile, const av1_guess_place& at );

	void av1_edges_read ( av1_tile& tile, const av1_guess_place& at );

	void av1_guess_flat ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left );

	void av1_guess_paeth ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left );

	void av1_guess_smooth ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left );

	void av1_guess_filled ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left, int32_t kind );

	void av1_guess_tilted ( const av1_decoder& of, const av1_tile& tile, const av1_guess_place& at, uint16_t* above, uint16_t* left );

	void av1_guess_rising ( const av1_guess_place& at, const uint16_t* above, int32_t step, int32_t twice );

	void av1_guess_falling ( const av1_guess_place& at, const uint16_t* left, int32_t step, int32_t twice );

	void av1_guess_between ( const av1_guess_place& at, const uint16_t* above, const uint16_t* left, int32_t step_across, int32_t step_down, int32_t twice_above, int32_t twice_left );

	bool av1_near_smooth ( const av1_decoder& of, const av1_tile& tile, int32_t plane );

	bool av1_smooth_at ( const av1_decoder& of, int32_t row, int32_t col, int32_t plane );

	int32_t av1_edge_strength ( int32_t sides, bool smooth, int32_t turn );

	bool av1_edge_doubles ( int32_t sides, bool smooth, int32_t turn );

	void av1_edge_filter ( uint16_t* edge, int32_t count, int32_t strength );

	void av1_edge_double ( uint16_t* edge, int32_t count, int32_t most );

	void av1_guess_shared ( const av1_decoder& of, av1_tile& tile, const av1_guess_place& at );

	inline constexpr uint8_t av1_angles [ 9 ] = { 0, 90, 180, 45, 135, 113, 157, 203, 67 };

}