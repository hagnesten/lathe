#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "play/hearing/hearing.h"

#define HEARING_TESTS_FRAMES 4800

namespace tests {

	void hearing_tone_file ( const stock::text& path );

	void hearing_energy ( play::hearing_state& state, float& left, float& right );

	void hearing_shapes_by_distance_and_side ( check& report );

	void hearing_plays_emitters_where_they_are ( check& report );

	void hearing_plays_cues_from_game_code ( check& report );

	void hearing_tests ( suite& into );

}