#pragma once

#include "tests/suite/suite.h"
#include "tests/mixing_tests/mixing_tests.h"

#define PLANTING_TESTS_MORE 5

namespace tests {

	bool planting_bench ( check& report, mixing_bench& made, const char* path );

	stock::text planting_file ( const mixing_bench& made, const char* path );

	void planting_show ( mixing_bench& made, float width, float height );

	const gui::node* planting_row ( const mixing_bench& made, const char* field );

	const gui::node* planting_button ( const mixing_bench& made, const char* words );

	int32_t planting_models ( const mixing_bench& made, stock::text& last );

	bool planting_names ( const mixing_bench& made, const char* model );

	void planting_actions_edit_the_file_and_undo ( check& report );

	void planting_actions_refuse_what_would_break_it ( check& report );

	void planting_places_a_grove_in_one_step ( check& report );

	void planting_view_drags_types_and_picks ( check& report );

	void planting_view_turns_grows_and_varies ( check& report );

	void planting_finds_files_beside_the_project ( check& report );

	void planting_ships_the_recipe_and_its_pictures ( check& report );

	void planting_view_measures_up ( check& report );

	void planting_tests ( suite& into );

}