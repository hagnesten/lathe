#pragma once

#include "tests/suite/suite.h"
#include "code/loader/making/making.h"
#include "content/teaching/teaching.h"

#define TEACHING_TESTS_SIDE 4
#define TEACHING_TESTS_FRAMES 480
#define TEACHING_TESTS_DAMAGE 1500

namespace tests {

	void teaching_dots ( const lathe::import_source& from, lathe::import_result& into );

	void teaching_shed ( const lathe::import_source& from, lathe::import_result& into );

	void teaching_beep ( const lathe::import_source& from, lathe::import_result& into );

	void teaching_loud ( const lathe::import_source& from, lathe::import_result& into );

	void teaching_nothing ( const lathe::import_source& from, lathe::import_result& into );

	void teaching_wrong ( const lathe::import_source& from, lathe::import_result& into );

	bool teaching_made ( void ( *run ) ( const lathe::import_source& from, lathe::import_result& into ), lathe::import_kind kind, const char* words, stock::list < uint8_t >& out, stock::text& why );

	content::taught_reader teaching_reader ( const char* ending, uint64_t stamp, const void* owner );

	void importers_are_read_from_code ( check& report );

	void importers_make_every_kind ( check& report );

	void importers_say_what_is_wrong ( check& report );

	void importers_read_words ( check& report );

	void importers_survive_damaged_files ( check& report );

	void importers_go_through_the_cache_and_settings ( check& report );

	void importers_come_and_go_with_the_code ( check& report );

	void importers_ship_with_the_game ( check& report );

	void teaching_tests ( suite& into );

}