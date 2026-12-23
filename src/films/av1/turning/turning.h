#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"

#define AV1_TURN_FIXED 12
#define AV1_TURN_SIDE 32
#define AV1_TURN_THIN 2896
#define AV1_SINE_1 1321
#define AV1_SINE_2 2482
#define AV1_SINE_3 3344
#define AV1_SINE_4 3803

namespace films {

	enum class av1_turn_kind : uint8_t {

		EVEN,
		ODD,
		NONE,
		LOSSLESS

	};

	int32_t av1_cosine ( int32_t angle );

	int32_t av1_mirror ( int32_t value, int32_t bits );

	template < typename wide >
	void av1_rotate ( int32_t*& a, int32_t*& b, int32_t angle, bool swap, int32_t lanes );

	void av1_cross ( int32_t* a, int32_t* b, int32_t top, int32_t lanes );

	template < typename wide >
	void av1_turn_even ( int32_t** at, int32_t log, int32_t top, int32_t lanes );

	template < typename wide >
	void av1_turn_even_open ( int32_t** at, int32_t log, int32_t top, int32_t lanes );

	template < typename wide >
	void av1_turn_even_close ( int32_t** at, int32_t log, int32_t top, int32_t lanes );

	template < typename wide >
	void av1_turn_odd_4 ( int32_t** at, int32_t lanes );

	template < typename wide >
	void av1_turn_odd ( int32_t** at, int32_t log, int32_t top, int32_t lanes );

	template < typename wide >
	void av1_turn_none ( int32_t** at, int32_t log, int32_t lanes );

	void av1_turn_lossless ( int32_t** at, int32_t shift, int32_t lanes );

	template < typename wide >
	void av1_turn_line ( int32_t** at, av1_turn_kind kind, int32_t log, int32_t top, int32_t lanes );

	template < typename wide >
	void av1_turn_block ( av1_tile& tile, int32_t tx, int32_t type, uint16_t* to, int64_t stride, int32_t depth );

	void av1_turn ( av1_tile& tile, int32_t tx, int32_t type, uint16_t* to, int64_t stride, int32_t depth );

	inline constexpr av1_turn_kind av1_turns_down [ 16 ] = {

		av1_turn_kind::EVEN, av1_turn_kind::ODD, av1_turn_kind::EVEN, av1_turn_kind::ODD, av1_turn_kind::ODD, av1_turn_kind::EVEN, av1_turn_kind::ODD, av1_turn_kind::ODD,
		av1_turn_kind::ODD, av1_turn_kind::NONE, av1_turn_kind::EVEN, av1_turn_kind::NONE, av1_turn_kind::ODD, av1_turn_kind::NONE, av1_turn_kind::ODD, av1_turn_kind::NONE

	};

	inline constexpr av1_turn_kind av1_turns_across [ 16 ] = {

		av1_turn_kind::EVEN, av1_turn_kind::EVEN, av1_turn_kind::ODD, av1_turn_kind::ODD, av1_turn_kind::EVEN, av1_turn_kind::ODD, av1_turn_kind::ODD, av1_turn_kind::ODD,
		av1_turn_kind::ODD, av1_turn_kind::NONE, av1_turn_kind::NONE, av1_turn_kind::EVEN, av1_turn_kind::NONE, av1_turn_kind::ODD, av1_turn_kind::NONE, av1_turn_kind::ODD

	};

}