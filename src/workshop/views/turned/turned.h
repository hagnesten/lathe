#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"
#include "graphics/canvas/canvas.h"

#define TURNED_VIEW_PREVIEW_LEAST 96.0f
#define TURNED_VIEW_PREVIEW_MOST 420.0f
#define TURNED_VIEW_LABEL 120.0f

namespace workshop {

	void views_turned ( shell& made );

	void views_turned_field ( shell& made, const char* key, const char* name, const char* note, stock::text& value, const char* browse );

	void views_turned_light ( shell& made );

	void views_turned_buttons ( shell& made, stock::text& wanted );

	void views_turned_sheet ( shell& made );

	void views_turned_preview ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

}