#pragma once

#include "tests/suite/suite.h"
#include "workshop/listing/listing.h"
#include "workshop/shell/shell.h"

namespace tests {

	struct content_opening {

		const char* ending = nullptr;
		const char* line = nullptr;

	};

	bool content_bench ( stock::text& root, stock::text& project_file );

	void content_lists_folders_first_with_kinds ( check& report );

	void content_actions_list_and_show ( check& report );

	void content_actions_take_folders_from_the_game ( check& report );

	void content_view_browses_the_game_folder ( check& report );

	const gui::node* content_tile ( const workshop::shell& made, const char* start );

	bool content_open_tile ( workshop::shell& made, const char* start );

	void content_double_click_names_the_file ( check& report );

	void content_double_click_watches_a_recording ( check& report );

	void content_double_click_opens_a_sound ( check& report );

	void content_finder_finds_actions_entities_and_files ( check& report );

	void content_tests ( suite& into );

}