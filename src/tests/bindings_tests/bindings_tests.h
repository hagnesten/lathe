#pragma once

#include "tests/suite/suite.h"
#include "tests/mixing_tests/mixing_tests.h"

namespace tests {

	bool bindings_bench_open ( check& report, mixing_bench& made, const char* actions );

	stock::text bindings_file ( const mixing_bench& made );

	void bindings_show ( mixing_bench& made );

	void bindings_press ( mixing_bench& made, const char* key );

	void input_actions_edit_the_file_and_undo ( check& report );

	void input_actions_refuse_what_would_break_it ( check& report );

	void the_input_view_makes_a_file_and_binds_keys ( check& report );

	void the_input_view_shows_what_is_held_while_playing ( check& report );

	void the_input_view_shows_every_device ( check& report );

	void bindings_tests ( suite& into );

}