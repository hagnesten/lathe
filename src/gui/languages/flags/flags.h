#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define FLAGS_COUNT 14
#define FLAGS_PARTS 74
#define FLAGS_NONE 0
#define FLAGS_OTHER -1
#define FLAGS_ACROSS 3.0f
#define FLAGS_DOWN 2.0f
#define FLAGS_SAMPLES 5
#define FLAGS_ROUND 0.16f
#define FLAGS_EDGE 0.35f
#define FLAGS_WIDTH 20.0f
#define FLAGS_PENTAGRAM 0.309017f

namespace gui {

	enum class flag_kind : uint8_t {

		BOX,
		DISC,
		HALF,
		STAR,
		DIAMOND,
		BAND

	};

	struct flag_part {

		flag_kind kind = flag_kind::BOX;
		float x = 0.0f;
		float y = 0.0f;
		float a = 0.0f;
		float b = 0.0f;
		float angle = 0.0f;
		uint32_t color = 0u;

	};

	typedef bool ( *flag_maker ) ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	struct flag_row {

		const char* code = nullptr;
		const char* key = nullptr;
		int32_t first = 0;
		int32_t count = 0;
		flag_maker maker = nullptr;

	};

	extern const flag_part flags_parts [ FLAGS_PARTS ];

	extern const flag_row flags_rows [ FLAGS_COUNT ];

	int32_t flags_find ( const char* code );

	bool flags_inside ( const flag_part& part, float x, float y );

	uint32_t flags_color ( const flag_row& row, float x, float y );

	bool flags_covers ( float x, float y );

	bool flags_pixels ( const flag_row& row, int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

	template < int32_t at >
	bool flags_made ( int32_t side, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

		return flags_pixels ( flags_rows [ at ], side, width, height, rgba );

	}

}