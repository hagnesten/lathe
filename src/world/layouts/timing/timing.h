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
		ROWS_FIELD ( lathe::input, axes ),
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
	inline constexpr field_row rows_fields < lathe::local_inputs > [ ] = {

		ROWS_FIELD ( lathe::local_inputs, present, .tip = "A bit for each player who has joined on this computer" ),
		ROWS_FIELD ( lathe::local_inputs, spare, .spare = true ),
		ROWS_FIELD ( lathe::local_inputs, players )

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
	inline constexpr const char* rows_words < lathe::cursor_mode > [ ] = { "auto", "shown", "held" };

	template < >
	inline constexpr field_row rows_fields < lathe::cursor > [ ] = {

		ROWS_FIELD ( lathe::cursor, mode, .names = rows_names < lathe::cursor_mode > ( ), .tip = "Whether the mouse turns the view or moves the pointer. auto holds it while an action that mouse motion turns is on" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::flow > [ ] = {

		ROWS_FIELD ( lathe::flow, speed, .tip = "How fast the game runs against the clock, on top of the project's own speed. A tick keeps its length, there are only more or fewer of them a second" ),
		ROWS_FIELD ( lathe::flow, paused, .tip = "While it is not 0, only the tick systems marked always run" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::random_settings > [ ] = {

		ROWS_FIELD ( lathe::random_settings, seed, .tip = "Every system's random numbers follow from it; the same seed gives the same game" )

	};

}