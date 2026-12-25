#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"
#include "program/reusing/reusing.h"

namespace tests {

	program::shadowing shadowing_of ( const char* words );

	void shadowing_write ( const stock::text& folder, const char* name, const char* words );

	void shadowing_list ( const stock::text& folder, program::reusing_job& job );

	stock::text shadowing_key ( check& report, const stock::text& folder, program::reusing_job& job );

	bool shadowing_ready ( check& report, stock::text& folder, program::reusing_job& reads, program::reusing_job& other );

	void shadowing_reads_every_include ( check& report );

	void shadowing_is_unclear_about_what_it_cannot_read ( check& report );

	void shadowing_new_files_in_the_way_change_only_their_readers ( check& report );

	void shadowing_unrelated_files_change_nothing ( check& report );

	void shadowing_sees_files_outside_the_listing ( check& report );

	void shadowing_unclear_sources_are_never_kept ( check& report );

	void shadowing_files_that_come_or_go_during_a_compile_are_not_kept ( check& report );

	void shadowing_tests ( suite& into );

}