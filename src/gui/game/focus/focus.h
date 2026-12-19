#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gui/nodes/nodes.h"

#define FOCUS_NONE -1
#define FOCUS_ACROSS_WEIGHT 2.0f

namespace gui {

	struct focus_spot {

		uint64_t id = 0;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	bool focus_takes ( const node& one );

	void focus_gather ( const stock::list < node >& nodes, int32_t from, stock::list < focus_spot >& out );

	int32_t focus_find ( const stock::list < focus_spot >& spots, uint64_t id );

	int32_t focus_step ( const stock::list < focus_spot >& spots, int32_t current, int32_t dx, int32_t dy, bool wrap );

	int32_t focus_order ( const stock::list < focus_spot >& spots, int32_t current, int32_t step, bool wrap );

	float focus_gap ( float low, float high, float other_low, float other_high );

}