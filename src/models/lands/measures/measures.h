#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/lands/surveys/surveys.h"

#define MEASURES_ENDINGS 6
#define MEASURES_VOID -32768
#define MEASURES_DEGREE 111320.0f
#define MEASURES_GRID_WORDS 6
#define MEASURES_GRID_VOID -9999.0

namespace models {

	enum class measure_kind : uint8_t {

		NONE,
		SMALL,
		WHOLE,
		REAL,
		PLAIN,
		SURVEY,
		GRID

	};

	measure_kind measures_kind ( const stock::text& path );

	bool measures_read ( const stock::text& path, const stock::list < uint8_t >& bytes, land_survey& out, stock::text& why );

	bool measures_sides ( const stock::text& name, measure_kind kind, int64_t size, int32_t ( &sides ) [ 2 ], int32_t& deep );

	void measures_cells ( const stock::text& name, land_survey& out, const int32_t ( &sides ) [ 2 ] );

	bool measures_swapped ( const stock::list < uint8_t >& bytes, int32_t across );

	bool measures_grid ( const stock::list < uint8_t >& bytes, stock::list < float >& heights, stock::list < uint8_t >& clear, land_survey& out, int32_t ( &sides ) [ 2 ], stock::text& why );

	bool measures_level ( stock::list < float >& heights, const stock::list < uint8_t >& clear, bool always, land_survey& out );

	bool measures_write ( const land_survey& from, const stock::text& path, stock::list < uint8_t >& out, stock::text& why );

}