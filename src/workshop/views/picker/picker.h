#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define PICKER_SQUARE 168.0f
#define PICKER_STRIP 16.0f
#define PICKER_HUES 6
#define PICKER_MARK 5.0f
#define PICKER_PREVIEW 28.0f
#define PICKER_STEP 0.01
#define PICKER_NONE 0
#define PICKER_DRAGGING 1
#define PICKER_DONE 2

namespace workshop {

	bool views_picker_hex ( shell& made, double* rgba );

	void views_picker_drag ( color_picking& state, const gui::node& held, float x, float y );

	int32_t views_picker ( shell& made, double* rgba );

	void views_picker_band ( graphics::canvas& paint, float x, float y, float width, float height, const float* from, const float* to, bool down );

	void views_picker_square ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_picker_hue ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_picker_alpha ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	int32_t views_picker_place ( shell& made, int32_t at, float width, float height );

	bool views_picker_inside ( const gui::context& ui, int32_t at );

}