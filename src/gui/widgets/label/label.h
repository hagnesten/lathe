#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

namespace gui {

	int32_t label ( context& ui, const char* words, tone ink = tone::TEXT, int32_t index = 0 );

	int32_t label_name ( context& ui, const char* name, tone ink = tone::TEXT, int32_t index = 0 );

	stock::text label_lines ( const context& ui, const stock::text& words, float room, float text_size = 0.0f, const fonts::face* font = nullptr );

	stock::text label_line ( const stock::text& words, int32_t from, int32_t to );

	int32_t paragraph ( context& ui, const char* words, tone ink = tone::TEXT );

	void keep_end ( context& ui, int32_t at );

	void keep_start ( context& ui, int32_t at );

}