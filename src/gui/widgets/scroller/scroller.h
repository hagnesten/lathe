#pragma once

#include "stock/essentials/integers/integers.h"
#include "gui/nodes/nodes.h"

#define SCROLLER_STEP 48.0f
#define SCROLLER_BAR 3.0f
#define SCROLLER_ROWS_FIRST 40.0f

namespace gui {

	int32_t scroller ( context& ui, const char* key, float gap = 0.0f, float padding = 0.0f, int32_t index = 0 );

	int32_t scroller_across ( context& ui, const char* key, float gap = 0.0f, float padding = 0.0f, int32_t index = 0 );

	void scroller_turn ( context& ui, int32_t at, float notches );

	float scroller_hidden ( const node& one );

	void scroller_heading ( context& ui, int32_t at, int32_t last );

	int32_t scroller_rows_begin ( context& ui, int32_t at, int32_t count, float height, int32_t& last );

	void scroller_rows_end ( context& ui, int32_t count, float height, int32_t last );

	void scroller_reveal ( context& ui, int32_t at, int32_t row, float height );

}