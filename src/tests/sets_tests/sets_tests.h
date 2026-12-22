#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/sources/sets/sets.h"
#include "ship/bundle/bundle.h"

#define SETS_TESTS_PICKS 8000

namespace tests {

	void sets_start ( const char* letters, sound::sound_set& out );

	void sets_picks ( const sound::sound_set& from, int32_t count, stock::list < int32_t >& out );

	void sets_click_file ( const stock::text& path, float level );

	void sets_files_come_back_as_written ( check& report );

	void sets_random_follows_the_weights ( check& report );

	void sets_random_avoids_the_last_ones ( check& report );

	void sets_shuffle_plays_each_once_a_round ( check& report );

	void sets_sequence_and_together_keep_their_order ( check& report );

	void sets_choices_pick_the_surface ( check& report );

	void sets_play_from_an_emitter_with_waits ( check& report );

	void sets_play_at_a_place ( check& report );

	bool sets_packed ( const ship::ship_result& result, const char* path );

	void sets_are_made_and_shipped_with_their_sounds ( check& report );

	void sets_tests ( suite& into );

}