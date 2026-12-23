#pragma once

#include "tests/suite/suite.h"
#include "code/compile/link/coff/coff.h"

namespace tests {

	stock::text system_layout_problem ( const char* letters );

	void system_layout_table ( const code::coff_object& made, const char* name, stock::writer& out );

	void system_layout_places_members_and_bases ( check& report );

	void system_layout_writes_tables ( check& report );

	void system_layout_keeps_tables_with_the_key_function ( check& report );

	void system_layout_refuses_two_last_overriders ( check& report );

	void system_layout_mixes_with_clang ( check& report );

	void system_layout_sizes_enums_by_their_values ( check& report );

	void system_layout_tests ( suite& into );

}