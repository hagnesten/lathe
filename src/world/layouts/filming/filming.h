#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::film > [ ] = {

		ROWS_FIELD ( lathe::film, file, .asset = TYPES_ASSET_FILM, .tip = "A film, a GIF, the first of a numbered row of pictures such as shot_0001.png, or the web address of a film" ),
		ROWS_FIELD ( lathe::film, screen, .tip = "The picture name that shows it; empty is the name of the file" ),
		ROWS_FIELD ( lathe::film, bus, .tip = "The mixer bus its sound plays through; empty is the master" ),
		ROWS_FIELD ( lathe::film, time, .step = 0.1f, .least = 0.0, .most = 360000.0, .tip = "Seconds from its start" ),
		ROWS_FIELD ( lathe::film, length, .tip = "Seconds it runs, filled in as it plays" ),
		ROWS_FIELD ( lathe::film, speed, .least = 0.05, .most = 8.0, .tip = "The sound keeps its pitch" ),
		ROWS_FIELD ( lathe::film, volume, .least = 0.0, .most = 4.0 ),
		ROWS_FIELD ( lathe::film, playing ),
		ROWS_FIELD ( lathe::film, loop ),
		ROWS_FIELD ( lathe::film, ended, .tip = "Turns on when it reaches its end, and off when it plays again" ),
		ROWS_FIELD ( lathe::film, spare, .spare = true )

	};

}