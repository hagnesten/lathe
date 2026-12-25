#pragma once

#include "tests/suite/suite.h"
#include "graphics/canvas/canvas.h"
#include "workshop/listing/listing.h"
#include "workshop/shell/shell.h"

#define CONTENT_STRIPES_SIDE 288

namespace tests {

	struct content_stripes {

		stock::text path;
		float side = 0.0f;
		float scale = 1.0f;

	};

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

	void content_tiles_change_their_size ( check& report );

	bool content_stripes_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void content_pictures_are_made_at_their_size ( check& report );

	void content_tests ( suite& into );

}