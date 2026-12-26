#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define LAND_ENDING ".land"
#define LAND_BYTES_MOST 65536
#define LAND_TILES_MOST 64
#define LAND_TILE "tile"
#define LAND_SIZE_LEAST 0.01
#define LAND_SIZE_MOST 1000000.0
#define LAND_DETAIL_MOST 1000.0

namespace models {

	struct land_plan {

		stock::text heights;
		float size [ 3 ] = { 100.0f, 10.0f, 100.0f };
		int32_t tiles [ 2 ] = { 1, 1 };
		float detail = 0.1f;

	};

	struct land_asked {

		int32_t tile [ 2 ] = { -1, -1 };

	};

	bool lands_is ( const stock::text& path );

	bool lands_parse ( const char* letters, int32_t size, land_plan& out, stock::text& why );

	stock::text lands_write ( const land_plan& from );

	bool lands_ask ( const stock::text& words, const land_plan& of, land_asked& out, stock::text& why );

	stock::text lands_tile ( const stock::text& path, int32_t column, int32_t row );

}