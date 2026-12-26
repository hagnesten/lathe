#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/face/face.h"
#include "fonts/file/view/view.h"
#include "fonts/writing/builder/builder.h"

#define TRIMMING_CODES_MOST 0x110000
#define TRIMMING_STEPS_MOST 67108864
#define TRIMMING_CFF_END 14
#define TRIMMING_PICTURE_MOST 16777216

namespace fonts {

	struct trimming_span {

		uint32_t first = 0;
		uint32_t last = 0;

	};

	struct trimming {

		face from;
		stock::list < uint8_t > kept;
		stock::list < uint32_t > fresh;
		stock::list < builder_code > codes;
		int64_t steps = 0;

	};

	bool trimming_step ( trimming& made, int64_t amount );

	void trimming_keep ( trimming& made, uint32_t glyph );

	bool trimming_kept ( const trimming& made, uint32_t glyph );

	void trimming_codes ( trimming& made, const stock::list < trimming_span >& wanted );

	void trimming_parts ( trimming& made );

	void trimming_apple ( const trimming& made, stock::list < uint8_t >& out );

	void trimming_google ( const trimming& made, stock::list < uint8_t >& places, stock::list < uint8_t >& pictures );

	bool trimming_covered ( trimming& made, const view& table, int64_t at, stock::list < uint32_t >& out );

	bool trimming_swaps ( trimming& made );

	bool trimming_swap ( trimming& made, int32_t kind, const view& table );

	void trimming_glyf ( const trimming& made, stock::list < uint8_t >& glyf, stock::list < uint8_t >& loca );

	bool trimming_cff ( const trimming& made, stock::list < uint8_t >& out );

	void trimming_cmap ( const trimming& made, stock::list < uint8_t >& out );

	bool trimming_dropped ( uint32_t name );

	bool trimming_write ( const view& file, const stock::list < trimming_span >& wanted, stock::list < uint8_t >& out );

}