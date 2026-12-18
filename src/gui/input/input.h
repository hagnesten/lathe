#pragma once

#include "stock/essentials/integers/integers.h"

namespace gui {

	struct pointer_state {

		float x = -1.0f;
		float y = -1.0f;
		bool down = false;
		bool inside = false;

	};

	bool input_hits ( const pointer_state& pointer, float x, float y, float width, float height );

}