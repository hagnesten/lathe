#pragma once

#include "tests/suite/suite.h"
#include "code/live/watch/watch.h"
#include "program/doing/doing.h"
#include "workshop/shell/shell.h"

namespace tests {

	bool enlisting_waits ( program::doing_state& state, workshop::shell& made, code::live_watch& watch );

	bool enlisting_file_holds ( const stock::text& path, const char* words );

	double enlisting_depth ( const play::play_state& play, uint64_t id );

	void enlisting_controls_take_free_numbers ( check& report );

	void enlisting_adds_a_player_to_a_project ( check& report );

	void enlisting_places_every_kind ( check& report );

	void enlisting_tests ( suite& into );

}