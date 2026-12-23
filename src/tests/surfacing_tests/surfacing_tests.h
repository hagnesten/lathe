#pragma once

#include "tests/suite/suite.h"
#include "tests/mixing_tests/mixing_tests.h"

namespace tests {

	bool surfacing_bench ( check& report, mixing_bench& made, const char* path );

	stock::text surfacing_file ( const mixing_bench& made, const char* path );

	void surfacing_show ( mixing_bench& made, float width, float height );

	const gui::node* surfacing_row ( const mixing_bench& made, const char* words );

	void surfacing_actions_edit_the_file_and_undo ( check& report );

	void surfacing_starters_are_whole ( check& report );

	void surfacing_starts_from_the_folder_of_the_game ( check& report );

	void surfacing_actions_refuse_what_would_break_it ( check& report );

	void surfacing_view_drags_types_and_clears ( check& report );

	void surfacing_view_measures_up ( check& report );

	void surfacing_code_shows_its_values ( check& report );

	void surfacing_ships_what_a_material_names ( check& report );

	void surfacing_finds_files_beside_the_project ( check& report );

	void surfacing_tests ( suite& into );

}