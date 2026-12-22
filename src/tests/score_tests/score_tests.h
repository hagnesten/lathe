#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "play/conductor/conductor.h"
#include "sound/mixing/mixer/mixer.h"

#define SCORE_TESTS_RATE 48000
#define SCORE_TESTS_LEAD 1440
#define SCORE_TESTS_BLOCK 480

namespace tests {

	struct score_bench {

		stock::text root;
		play::conductor band;
		sound::mixer mix;
		stock::list < float > heard;

		score_bench ( ) = default;

		score_bench ( const score_bench& ) = delete;

		score_bench& operator = ( const score_bench& ) = delete;

		~score_bench ( );

	};

	void score_file ( const stock::text& path, int32_t frames, float level );

	bool score_open ( check& report, score_bench& made, const char* letters );

	void score_play ( score_bench& made, int32_t frames );

	void score_waits_for_reels ( const play::conductor& band );

	int64_t score_first_over ( const score_bench& made, int64_t from, float level );

	void score_files_say_what_is_wrong ( check& report );

	void score_finds_beats_through_tempo_changes ( check& report );

	void score_commands_wait_for_their_frame ( check& report );

	void score_parts_change_on_the_bar ( check& report );

	void score_parts_repeat_without_drift ( check& report );

	void score_intro_goes_on_by_itself ( check& report );

	void score_layers_fade_and_stay_set ( check& report );

	void score_change_of_mind_is_not_heard ( check& report );

	void score_plays_from_game_code ( check& report );

	void score_tests ( suite& into );

}