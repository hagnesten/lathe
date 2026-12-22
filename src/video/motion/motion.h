#pragma once

#include "stock/essentials/integers/integers.h"
#include "video/coins/coins.h"
#include "video/planes/planes.h"

#define MOTION_LONG_BITS 10
#define MOTION_ODDS 19
#define MOTION_SIZES 1024
#define MOTION_WHOLE 8
#define MOTION_PAST 128
#define MOTION_STRIDE_FIRST 16
#define MOTION_TAPS 6
#define MOTION_WAYS 4

namespace video {

	enum class motion_way : uint8_t {

		STILL,
		NEAREST,
		NEAR,
		FRESH

	};

	struct motion {

		int16_t row = 0;
		int16_t column = 0;

		bool operator == ( const motion& other ) const;

	};

	struct moved_square {

		motion by;
		bool moved = false;

	};

	struct motion_limits {

		int32_t top = 0;
		int32_t bottom = 0;
		int32_t left = 0;
		int32_t right = 0;

		motion hold ( motion from ) const;

		bool holds ( motion one ) const;

	};

	struct motion_guesses {

		motion nearest;
		motion near;
		motion best;
		uint8_t odds [ MOTION_WAYS ] = { };

	};

	struct motion_costs {

		int32_t of [ 2 ] [ MOTION_SIZES ] = { };

		void begin ( const coin_costs& costs );

		int32_t change ( motion from, motion to ) const;

	};

	struct motion_search {

		const plane* before = nullptr;
		const uint8_t* wanted = nullptr;
		int32_t stride = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t bit = 0;
		motion_limits limits;
		const motion_guesses* guesses = nullptr;
		const motion_costs* costs = nullptr;

		int64_t score ( motion one ) const;

		motion find ( const motion* starts, int32_t count ) const;

	};

	extern const uint8_t motion_odds [ 2 ] [ MOTION_ODDS ];

	extern const uint8_t motion_update_odds [ 2 ] [ MOTION_ODDS ];

	extern const uint8_t motion_way_odds [ 6 ] [ MOTION_WAYS ];

	extern const int16_t motion_taps [ MOTION_WHOLE ] [ MOTION_TAPS ];

	motion_limits motion_bounds ( int32_t x, int32_t y, int32_t across, int32_t down );

	motion_guesses motion_guess ( const moved_square* squares, int32_t x, int32_t y, int32_t across, const motion_limits& limits );

	int32_t motion_way_cost ( const coin_costs& costs, const motion_guesses& guesses, motion_way way );

	void motion_way_write ( const motion_guesses& guesses, motion_way way, coin_writer& out );

	void motion_change_write ( motion from, motion to, coin_writer& out );

	void motion_draw ( const plane& from, int32_t x, int32_t y, int32_t side, motion by, uint8_t* to, int32_t stride );

	int32_t motion_apart ( const uint8_t* a, int32_t a_stride, const uint8_t* b, int32_t b_stride, int32_t side );

	template < typename known >
	void motion_part_walk ( int32_t part, int32_t change, const known& coin ) {

		int32_t size = ( change < 0 ? -change : change ) / 2;
		const uint8_t* odds = motion_odds [ part ];

		coin ( size > 7, odds [ 0 ] );

		if ( size > 7 ) {

			const uint8_t* bits = odds + 9;

			for ( int32_t i = 0; i < 3; i++ )
				coin ( ( size >> i & 1 ) != 0, bits [ i ] );

			for ( int32_t i = MOTION_LONG_BITS - 1; i > 3; i-- )
				coin ( ( size >> i & 1 ) != 0, bits [ i ] );

			if ( size > 15 )
				coin ( ( size >> 3 & 1 ) != 0, bits [ 3 ] );

		} else {

			bool high = size > 3;
			bool middle = ( size & 2 ) != 0;

			coin ( high, odds [ 2 ] );
			coin ( middle, odds [ high ? 6 : 3 ] );
			coin ( ( size & 1 ) != 0, odds [ ( high ? 7 : 4 ) + ( middle ? 1 : 0 ) ] );

		}

		if ( size > 0 )
			coin ( change < 0, odds [ 1 ] );

	}

}