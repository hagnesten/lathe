#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define IMPORTING_LINKS_MOST 100

namespace workshop {

	bool views_importing ( shell& made );

	void views_importing_head ( shell& made );

	void views_importing_notes ( shell& made, stock::text& wanted );

	void views_importing_instead ( shell& made, const stock::text& lost, stock::text& wanted );

	void views_importing_export ( shell& made );

	void views_importing_rows ( shell& made, stock::text& wanted );

	void views_importing_presets ( shell& made, stock::text& wanted );

	void views_importing_links ( shell& made, const char* words, const stock::list < stock::text >& files, bool there );

	stock::text views_importing_line ( const shell& made, action_line& line );

}