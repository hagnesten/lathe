#pragma once

#include "tests/suite/suite.h"
#include "workshop/listing/listing.h"

namespace tests {

	bool content_bench ( stock::text& root, stock::text& project_file );

	void content_lists_folders_first_with_kinds ( check& report );

	void content_actions_list_and_show ( check& report );

	void content_actions_take_folders_from_the_game ( check& report );

	void content_view_browses_the_game_folder ( check& report );

	void content_double_click_watches_a_recording ( check& report );

	void content_finder_finds_actions_entities_and_files ( check& report );

	void content_tests ( suite& into );

}