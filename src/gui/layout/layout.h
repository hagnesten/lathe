#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define LAYOUT_SCROLL_ROOM 6.0f
#define LAYOUT_NARROW 56.0f

namespace gui {

	void layout_measure ( context& ui, int32_t at );

	void layout_arrange ( context& ui, int32_t at, float x, float y, float width, float height );

	float layout_cap ( const context& ui, int32_t at, bool row, float over );

	int32_t layout_columns ( const node& one, float width );

	float layout_cell_width ( const node& one, float width );

	float layout_cell_height ( const node& one, float width );

	bool layout_apart ( const node& one );

	void layout_anchor ( context& ui, int32_t at, float x, float y, float width, float height );

	void layout_text ( const context& ui, const char* words, float size, float& width, float& height, const fonts::face* font = nullptr );

	float layout_snap ( float value );

}