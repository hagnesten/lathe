#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define GRADIENT_BAR 26.0f
#define GRADIENT_PIN 5.0f
#define GRADIENT_PIN_TALL 11.0f
#define GRADIENT_REACH 8.0f
#define GRADIENT_CHECKER 6.0f
#define GRADIENT_STEP 0.1

namespace workshop {

	void views_gradient_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_gradient_order ( const world::ramp& from, int32_t* order );

	int32_t views_gradient_shown ( shell& made, const world::ramp& shown, int32_t selected );

	int32_t views_gradient_bar ( shell& made, const char* key, world::ramp& edited );

	int32_t views_gradient_key ( shell& made, const char* key, world::ramp& edited );

}