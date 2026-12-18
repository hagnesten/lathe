#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define LAYOUT_SCROLL_ROOM 6.0f

namespace gui {

	void layout_measure ( context& ui, int32_t at );

	void layout_arrange ( context& ui, int32_t at, float x, float y, float width, float height );

	float layout_cap ( const context& ui, int32_t at, bool row, float over );

	int32_t layout_columns ( const node& one, float width );

	void layout_text ( const context& ui, const char* words, float size, float& width, float& height );

	float layout_snap ( float value );

}