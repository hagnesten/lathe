#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"

#define TILESHEETS_PIXELS 16
#define TILESHEETS_PIXELS_MOST 4096

namespace workshop {

	struct tilesheet_ask {

		stock::text file;
		stock::text part;
		int64_t width = 0;
		int64_t height = 0;
		int64_t margin = 0;
		int64_t spacing = 0;

	};

	struct tilesheet_cut {

		uint64_t id = 0;
		int32_t width = TILESHEETS_PIXELS;
		int32_t height = TILESHEETS_PIXELS;
		uint32_t browse = 0;

	};

	struct tilesheet_shape {

		stock::text picture;
		int32_t columns = 1;
		int32_t rows = 1;
		int32_t width = 0;
		int32_t height = 0;

	};

	void tilesheets_register ( action_registry& registry );

	bool tilesheets_cut ( action_context& at, const action_values& given, action_result& out );

	bool tilesheets_shape ( const stock::text& root, const tilesheet_ask& asked, tilesheet_shape& out, stock::text& why );

	bool tilesheets_layered ( const stock::list < uint8_t >& bytes, const tilesheet_ask& asked, tilesheet_shape& out, stock::text& why );

	bool tilesheets_plain ( const stock::list < uint8_t >& bytes, const tilesheet_ask& asked, tilesheet_shape& out, stock::text& why );

	int32_t tilesheets_follow ( document& doc, const stock::text& root, const stock::text& changed );

}