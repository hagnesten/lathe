#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/game/stage/stage.h"

#define TOUCHES_STICK 160.0f
#define TOUCHES_PRESS 88.0f
#define TOUCHES_KNOB 0.42f
#define TOUCHES_WAY 0.5f

namespace gui {

	int32_t touches_make ( stage& on, const lathe::ui_item& item, const char* key, lathe::ui_result& out );

	const stage_grip* touches_grip ( const stage& on, uint64_t widget );

	const stage_touchable* touches_at ( const stage& on, float x, float y );

	bool touches_covered ( const stage& on, float x, float y );

	bool touches_live ( const stage& on, uint64_t widget );

}