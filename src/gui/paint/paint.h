#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "gui/nodes/nodes.h"

namespace gui {

	void paint_all ( const context& ui, graphics::canvas& paint );

	void paint_node ( const context& ui, int32_t at, graphics::canvas& paint );

	void paint_words ( const context& ui, const node& one, const stock::text& words, tone ink, graphics::canvas& paint, bool centered );

}