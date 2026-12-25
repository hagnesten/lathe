#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define CONSOLE_MATCHES 6
#define CONSOLE_PAST 100

namespace workshop {

	void views_console ( shell& made );

	bool views_console_plays ( const shell& made );

	void views_console_run ( shell& made, const stock::text& line );

	void views_console_past ( shell& made );

	void views_console_write ( shell& made, const stock::text& words );

	void views_console_matches ( shell& made );

}