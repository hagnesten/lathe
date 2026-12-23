#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define WHEELS_REACH 0.5f
#define WHEELS_SIDE 96.0f
#define WHEELS_SIDE_LEAST 48.0f
#define WHEELS_SIDE_MOST 128.0f
#define WHEELS_BAR 16.0f
#define WHEELS_RIM 3.0f
#define WHEELS_RIM_PARTS 72
#define WHEELS_DOT 4.0f

namespace workshop {

	void views_wheels_parts ( const float* color, float* place, float& middle );

	void views_wheels_color ( const float* place, float middle, float usual, float* color );

	void views_wheels_disc ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_wheels_bar ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_wheels_drag ( const gui::node& held, float x, float y, bool disc, wheel_view& one );

	void views_wheels ( shell& made, const uint8_t* cell, stock::text& pending );

}