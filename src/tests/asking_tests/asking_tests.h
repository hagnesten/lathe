#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "content/asking/asking.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	void asking_costs ( const lathe::import_source& from, lathe::check_notes& notes );

	void asking_names ( const lathe::import_source& from, lathe::check_notes& notes );

	content::asked_check asking_sample ( const char* ending, uint64_t stamp, void ( *run ) ( const lathe::import_source&, lathe::check_notes& ), const void* owner );

	void game_checks_are_read_from_code ( check& report );

	void game_checks_say_what_is_wrong ( check& report );

	void game_checks_look_again_only_after_a_change ( check& report );

	void game_checks_stop_a_ship ( check& report );

	void asking_tests ( suite& into );

}