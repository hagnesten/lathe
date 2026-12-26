#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "models/splats/cloud/cloud.h"

#define LISTED_COLUMNS_MOST 16
#define LISTED_ROWS_LOOK 1000
#define LISTED_WORD_MOST 64

namespace models {

	struct listed_reading {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		int64_t line = 0;
		int32_t columns = 0;
		double values [ LISTED_COLUMNS_MOST ] = { };
		int32_t color = -1;
		int32_t bright = -1;
		double most = 0.0;
		double least = 0.0;

	};

	bool listed_read ( const uint8_t* bytes, int64_t size, splat_cloud& out, stock::text& why );

	int32_t listed_row ( listed_reading& state );

	bool listed_next ( listed_reading& state, stock::text& why );

	bool listed_columns ( listed_reading& state, stock::text& why );

	bool listed_gap ( uint8_t letter );

}