#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "fonts/file/face/face.h"
#include "workshop/shell/shell.h"
#include "workshop/takes/takes.h"

namespace tests {

	struct takes_bench {

		journal_bench bench;
		workshop::action_registry registry;
		workshop::action_context at;
		workshop::shell made;
		stock::list < uint8_t > bytes;
		fonts::face font;
		uint64_t cart = 0;
		uint64_t lamp = 0;

	};

	void takes_start ( takes_bench& made );

	bool takes_run ( takes_bench& made, const char* line );

	void takes_step_to ( takes_bench& made, int64_t tick );

	const animation::clip_track* takes_track ( const animation::clip_data& data, const char* channel );

	bool takes_clip ( const takes_bench& made, animation::clip_data& data );

	void takes_record_play_into_one_clip ( check& report );

	void takes_forget_what_a_rewind_takes_back ( check& report );

	void takes_turns_stay_on_the_near_reading ( check& report );

	void takes_keys_thin_to_the_corners ( check& report );

	void takes_button_records_a_component ( check& report );

	void takes_tests ( suite& into );

}