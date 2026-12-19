#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

namespace gui {

	int32_t row ( context& ui, const char* key, float gap = 0.0f, float padding = 0.0f, int32_t index = 0 );

	int32_t column ( context& ui, const char* key, float gap = 0.0f, float padding = 0.0f, int32_t index = 0 );

	int32_t panel ( context& ui, const char* key, tone fill, float gap = 0.0f, float padding = 0.0f, int32_t index = 0 );

	int32_t grid ( context& ui, const char* key, float cell_width, float cell_height, float gap, int32_t index = 0 );

	int32_t overlay ( context& ui, const char* key, float x, float y, float width, float height, tone fill );

	void blocking ( context& ui, int32_t at );

	void end ( context& ui );

	void size ( context& ui, int32_t at, float width, float height );

	void grow ( context& ui, int32_t at, float weight );

	void align ( context& ui, int32_t at, node_align how );

	int32_t space ( context& ui, const char* key, float weight, int32_t index = 0 );

}