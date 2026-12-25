#pragma once

#include "fonts/file/face/face.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "tests/suite/suite.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

namespace tests {

	struct singles_bench {

		needs_bench files;
		journal_bench scene;
		workshop::project opened;
		workshop::action_registry registry;
		workshop::action_context at;
		stock::list < uint8_t > bytes;
		fonts::face font;

	};

	bool singles_make ( singles_bench& bench, check& report );

	stock::text singles_words ( const singles_bench& bench, const char* relative );

	void objects_keep_only_what_differs ( check& report );

	void objects_refuse_what_does_not_fit ( check& report );

	void objects_are_edited_in_the_inspector ( check& report );

	void objects_are_made_and_opened_in_content ( check& report );

	void objects_are_picked_in_a_field ( check& report );

	void objects_in_fields_name_a_folder_struct ( check& report );

	float singles_damage ( const world::world& in, const char* path );

	void objects_change_while_the_game_plays ( check& report );

	void singles_tests ( suite& into );

}