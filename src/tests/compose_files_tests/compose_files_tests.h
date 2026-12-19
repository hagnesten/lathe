#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/compose_file/compose_file.h"

#define COMPOSE_FILES_TESTS_KEPT 6

namespace tests {

	struct compose_files_kept {

		stock::text values [ COMPOSE_FILES_TESTS_KEPT ];
		bool had [ COMPOSE_FILES_TESTS_KEPT ] = { };

	};

	extern const char* const compose_files_names [ COMPOSE_FILES_TESTS_KEPT ];

	stock::text compose_files_typed ( const os::compose_table* table, const uint32_t* keysyms, int32_t count );

	bool compose_files_write ( const stock::text& folder, const char* name, const char* words );

	void compose_files_keep ( compose_files_kept& kept );

	void compose_files_restore ( const compose_files_kept& kept );

	bool compose_files_system ( check& report, stock::text& folder );

	void compose_files_read_sequences_includes_and_overrides ( check& report );

	void compose_files_are_found_where_x_looks ( check& report );

	void compose_files_read_the_systems_own_file ( check& report );

	void wayland_compose_file_sequences_type_through_the_window ( check& report );

	void compose_files_tests ( suite& into );

}