#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "gui/nodes/nodes.h"

#define PAINT_DOTS "..."

namespace gui {

	void paint_all ( const context& ui, graphics::canvas& paint );

	void paint_node ( const context& ui, int32_t at, graphics::canvas& paint );

	void paint_words ( const context& ui, const node& one, const stock::text& words, tone ink, graphics::canvas& paint, bool centered );

	stock::text paint_fit ( const context& ui, const stock::text& words, float size, float room, bool from_end = false, bool both_ends = false );

	stock::text paint_fit_middle ( const context& ui, const stock::text& words, float size, float room );

	void paint_keys ( const context& ui, const node& one, tone ink, graphics::canvas& paint );

	void paint_glyph ( const node& one, const float* ink, graphics::canvas& paint );

}