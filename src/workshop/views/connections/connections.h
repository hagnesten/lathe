#pragma once

#include "stock/strings/text/text.h"
#include "workshop/shell/shell.h"

#define CONNECTIONS_CELLS 14
#define CONNECTIONS_KEY_LETTERS 16

namespace workshop {

	extern const float connections_widths [ CONNECTIONS_CELLS ];

	void views_connections ( shell& made );

	stock::text views_connections_soft ( const net::mend_book& of );

	stock::text views_connections_rights ( const net::rights_held& of );

	void views_connections_row ( shell& made, const char* key, const stock::text* cells, gui::tone ink );

}