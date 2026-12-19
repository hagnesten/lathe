#pragma once

#include "tests/suite/suite.h"
#include "os/window/window/window.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define DROP_TESTS_WAIT 5000000000ll

namespace tests {

	struct drop_seen {

		int32_t drops = 0;
		int32_t x = 0;
		int32_t y = 0;
		stock::list < stock::text > paths;

	};

	drop_seen drop_events ( const os::window* on, bool settle );

	drop_seen drop_wait ( const os::window* on, int32_t wanted );

	bool drop_from_another_program ( const os::window* to, int32_t x, int32_t y, bool wide, const char* const* paths, int32_t count );

	void drop_paths_come_from_uri_lists ( check& report );

	void wayland_files_dropped_from_another_program ( check& report );

	void x11_files_dropped_from_another_program ( check& report );

	void windows_files_dropped_from_another_program ( check& report );

	void drop_tests ( suite& into );

}