#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::tick > [ ] = {

		ROWS_FIELD ( lathe::tick, step ),
		ROWS_FIELD ( lathe::tick, number ),
		ROWS_FIELD ( lathe::tick, rate ),
		ROWS_FIELD ( lathe::tick, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::input > [ ] = {

		ROWS_FIELD ( lathe::input, move ),
		ROWS_FIELD ( lathe::input, look ),
		ROWS_FIELD ( lathe::input, buttons ),
		ROWS_FIELD ( lathe::input, pressed ),
		ROWS_FIELD ( lathe::input, aim ),
		ROWS_FIELD ( lathe::input, start_move ),
		ROWS_FIELD ( lathe::input, start_aim ),
		ROWS_FIELD ( lathe::input, start_buttons ),
		ROWS_FIELD ( lathe::input, lost ),
		ROWS_FIELD ( lathe::input, event_count ),
		ROWS_FIELD ( lathe::input, events )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::view > [ ] = {

		ROWS_FIELD ( lathe::view, width ),
		ROWS_FIELD ( lathe::view, height ),
		ROWS_FIELD ( lathe::view, blend ),
		ROWS_FIELD ( lathe::view, spare, .spare = true ),
		ROWS_FIELD ( lathe::view, time )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::random_settings > [ ] = {

		ROWS_FIELD ( lathe::random_settings, seed, .tip = "Every system's random numbers follow from it; the same seed gives the same game" )

	};

}