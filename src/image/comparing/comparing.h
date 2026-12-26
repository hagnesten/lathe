#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "image/picture/picture.h"

#define COMPARING_REACH 4
#define COMPARING_FINE 0.75f
#define COMPARING_WIDE 1.6f
#define COMPARING_AREAS_MOST 8

namespace image {

	struct comparing_area {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	struct comparing_rules {

		float far = 0.04f;
		comparing_area leave [ COMPARING_AREAS_MOST ];

	};

	struct comparing_result {

		double share = 0.0;
		float most = 0.0f;
		int32_t x = 0;
		int32_t y = 0;

	};

	bool comparing_run ( const picture& wanted, const picture& got, const comparing_rules& rules, comparing_result& out, picture* shown = nullptr );

	bool comparing_left ( const comparing_rules& rules, int32_t x, int32_t y );

	void comparing_blur ( const picture& from, float spread, stock::list < float >& out );

	void comparing_lab ( const float* linear, float* out );

	void comparing_mark ( const picture& wanted, float off, float far, bool left, int32_t x, int32_t y, picture& into );

}