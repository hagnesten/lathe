#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/noticing/noticing.h"

#define CALMING_HOLD 1000000000ll
#define CALMING_SETTLE 3000000000ll
#define CALMING_NEAR 66000000ll
#define CALMING_AWAY 200000000ll
#define CALMING_HIDDEN 100000000ll
#define CALMING_LOOK 1000000000ll
#define CALMING_WATCH 200000000ll
#define CALMING_SMOOTH 100

namespace os {

	struct window;

}

namespace program {

	struct calm_state {

		graphics::canvas_mark before;
		bool known = false;
		bool changed = false;
		int64_t busy_until = 0;
		int64_t looked = 0;
		float refresh = 0.0f;

	};

	void calming_wake ( calm_state& state, int64_t now, int64_t hold = CALMING_HOLD );

	bool calming_due ( calm_state& state, int64_t now );

	void calming_see ( calm_state& state, const graphics::canvas_mark& mark, int64_t now );

	int64_t calming_rest ( const calm_state& state, int64_t now, bool focused, bool hidden );

	float calming_refresh ( calm_state& state, const os::window* shown, int64_t now );

	int32_t calming_rate ( int32_t cap, float refresh );

	bool calming_synced ( int32_t cap, float refresh );

}