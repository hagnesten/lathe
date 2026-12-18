#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "gui/nodes/nodes.h"

#define PAINT_DOTS "..."
#define PAINT_MARK 2.0f
#define PAINT_ARROW 10.0f

namespace gui {

	void paint_all ( const context& ui, graphics::canvas& paint );

	void paint_node ( const context& ui, int32_t at, graphics::canvas& paint );

	void paint_words ( const context& ui, const node& one, const stock::text& words, tone ink, graphics::canvas& paint, bool centered );

	stock::text paint_fit ( const context& ui, const stock::text& words, float size, float room, bool from_end = false, bool both_ends = false );

	stock::text paint_fit_middle ( const context& ui, const stock::text& words, float size, float room );

	void paint_keys ( const context& ui, const node& one, tone ink, graphics::canvas& paint );

	void paint_glyph ( const context& ui, const node& one, const float* ink, graphics::canvas& paint );

	void paint_icon ( const context& ui, glyph shape, float x, float y, float size, const float* ink, graphics::canvas& paint );

	void paint_drawn ( glyph shape, float x, float y, float size, const float* ink, graphics::canvas& paint );

	void paint_logo ( const theme& look, float x, float y, float size, graphics::canvas& paint );

	bool paint_shade ( const theme& look, const node& one, tone rest, float* out );

	void paint_back ( const theme& look, const node& one, tone rest, graphics::canvas& paint );

	float paint_ease ( float amount );

}