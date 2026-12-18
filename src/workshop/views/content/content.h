#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define CONTENT_TILE_WIDTH 128.0f
#define CONTENT_TILE_HEIGHT 108.0f
#define CONTENT_REFRESH 60

namespace workshop {

	void views_content ( shell& made );

	void views_content_crumbs ( shell& made, const stock::text& root );

	void views_content_details ( shell& made );

	gui::glyph views_content_glyph ( listing_kind kind );

}