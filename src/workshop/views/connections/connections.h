#pragma once

#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"

#define CONNECTIONS_CELLS 9
#define CONNECTIONS_WIDTH 64.0f
#define CONNECTIONS_KEY_WIDTH 320.0f
#define CONNECTIONS_KEY_LETTERS 16

namespace workshop {

	void views_connections ( shell& made );

	void views_connections_row ( shell& made, const char* key, const stock::text* cells, gui::tone ink );

}