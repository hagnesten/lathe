#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::tick > [ ] = {

		ROWS_FIELD ( lathe::tick, step ),
		ROWS_FIELD ( lathe::tick, number ),
		ROWS_FIELD ( lathe::tick, rate )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::input > [ ] = {

		ROWS_FIELD ( lathe::input, move ),
		ROWS_FIELD ( lathe::input, look ),
		ROWS_FIELD ( lathe::input, buttons ),
		ROWS_FIELD ( lathe::input, pressed ),
		ROWS_FIELD ( lathe::input, event_count ),
		ROWS_FIELD ( lathe::input, events )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::view > [ ] = {

		ROWS_FIELD ( lathe::view, width ),
		ROWS_FIELD ( lathe::view, height ),
		ROWS_FIELD ( lathe::view, blend ),
		ROWS_FIELD ( lathe::view, time )

	};

}