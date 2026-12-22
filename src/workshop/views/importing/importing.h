#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define IMPORTING_LINKS_MOST 100
#define IMPORTING_DEEDS 4
#define IMPORTING_MATCH_WIDTH 92.0f

namespace workshop {

	bool views_importing ( shell& made );

	void views_importing_head ( shell& made );

	void views_importing_notes ( shell& made, stock::text& wanted );

	void views_importing_instead ( shell& made, const stock::text& lost, stock::text& wanted );

	void views_importing_vault ( shell& made );

	void views_importing_edit ( shell& made );

	void views_importing_export ( shell& made );

	void views_importing_rows ( shell& made, stock::text& wanted );

	void views_importing_presets ( shell& made, stock::text& wanted );

	void views_importing_rules ( shell& made, stock::text& wanted );

	bool views_importing_ruled ( shell& made, int32_t place, content::import_rule& rule );

	void views_importing_links ( shell& made, const char* words, const stock::list < stock::text >& files, bool there );

	stock::text views_importing_line ( const shell& made, action_line& line );

}