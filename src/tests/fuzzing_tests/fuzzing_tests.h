#pragma once

#include "tests/suite/suite.h"
#include "code/loader/host/host.h"
#include "play/fuzzing/fuzzing.h"

#define FUZZING_JUMP 2u
#define FUZZING_DUCK 8u

namespace tests {

	extern int32_t fuzzing_outside;

	struct fuzzing_bench {

		world::world authored;
		world::world_replay tape;
		stock::list < code::module_entry > modules;
		play::fuzz_wish wish;
		play::fuzz_found found;

		bool open ( check& report, code::module_entry entry );

	};

	void fuzzing_moves ( world::system_context& context );

	void fuzzing_breaks ( world::system_context& context );

	void fuzzing_strays ( world::system_context& context );

	int32_t fuzzing_sound ( lathe::registry* into );

	int32_t fuzzing_broken ( lathe::registry* into );

	int32_t fuzzing_stray ( lathe::registry* into );

	void fuzzing_finds_a_press_that_breaks_the_game ( check& report );

	void fuzzing_finds_what_is_kept_outside_the_world ( check& report );

	void fuzzed_input_stays_like_a_players ( check& report );

	void fuzzing_tests ( suite& into );

}