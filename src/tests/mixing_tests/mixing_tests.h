#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"
#include "fonts/file/face/face.h"

namespace tests {

	struct mixing_bench {

		journal_bench bench;
		workshop::action_registry registry;
		workshop::action_context at;
		workshop::shell made;
		workshop::project game;
		stock::list < code::module_entry > modules;
		stock::list < uint8_t > bytes;
		fonts::face font;
		stock::text folder;
		stock::text root;
		float high = 1080.0f;

	};

	bool mixing_bench_open ( check& report, mixing_bench& made, const char* mixer );

	void mixing_bench_close ( mixing_bench& made );

	stock::text mixing_file ( const mixing_bench& made );

	void mixing_show ( mixing_bench& made, float width, float height );

	void mixing_pointer ( mixing_bench& made, float x, float y, bool down, bool twice = false );

	const gui::node* mixing_strip ( const mixing_bench& made, const char* bus );

	const gui::node* mixing_within ( const mixing_bench& made, const gui::node* outer, gui::node_kind kind, const char* words );

	void mixing_click ( mixing_bench& made, const gui::node* target );

	void mixing_type ( mixing_bench& made, const char* words );

	void mixing_mix ( mixing_bench& made, int32_t frames );

	void mixer_actions_edit_the_file_and_undo ( check& report );

	void mixer_actions_refuse_what_would_break_it ( check& report );

	void mixer_create_gives_the_project_a_mixer ( check& report );

	void mixer_undo_works_while_the_game_plays ( check& report );

	void mixer_view_fades_types_and_undoes ( check& report );

	void mixer_view_edits_effects_and_moods ( check& report );

	void mixer_view_is_heard_and_shows_levels ( check& report );

	void mixer_view_measures_up ( check& report );

	void mixer_view_keeps_strips_in_one_row ( check& report );

	void mixing_tests ( suite& into );

}