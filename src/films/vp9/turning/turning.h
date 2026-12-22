#pragma once
#include "stock/essentials/integers/integers.h"

#define VP9_TURN_SIDE 32
#define VP9_TURN_FIXED 14
#define VP9_TURN_LOSSLESS 4
#define VP9_SINE_1 5283
#define VP9_SINE_2 9929
#define VP9_SINE_3 13377
#define VP9_SINE_4 15212

namespace films {

	int32_t vp9_cosine ( int32_t angle );

	int32_t vp9_mirror ( int32_t value, int32_t bits );

	template < typename cell, typename wide >
	void vp9_rotate ( cell*& a, cell*& b, int32_t angle, bool swap, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_cross ( cell* a, cell* b, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_rotate_pairs ( cell*& a, cell*& b, cell*& c, cell*& d, int32_t first, int32_t second, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_turn_even ( cell** at, int32_t log, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_turn_even_core ( cell** at, int32_t log, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_turn_odd ( cell** at, int32_t log, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_turn_odd_4 ( cell** at, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_turn_odd_8 ( cell** at, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_turn_odd_16 ( cell** at, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_turn_lossless ( cell** at, int32_t shift, int32_t lanes );

	template < typename cell, typename wide >
	void vp9_turn_block ( const int32_t* levels, int32_t log, int32_t type, int32_t last_row, int32_t last_col, uint16_t* to, int64_t stride, int32_t depth );

	void vp9_turn ( const int32_t* levels, int32_t log, int32_t type, int32_t last_row, int32_t last_col, uint16_t* to, int64_t stride, int32_t depth );

}