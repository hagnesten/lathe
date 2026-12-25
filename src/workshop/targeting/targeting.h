#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define TARGETING_ENTITY 1
#define TARGETING_FILE 2

namespace workshop {

	struct find_target {

		bool active = false;
		uint64_t entity = 0;
		stock::text field;
		stock::text title;
		int32_t kind = TARGETING_ENTITY;
		int32_t asset = 0;
		stock::text object;
		stock::text within;

	};

	const char* targeting_asset_name ( int32_t asset );

	stock::text targeting_text_value ( const stock::text& words );

}