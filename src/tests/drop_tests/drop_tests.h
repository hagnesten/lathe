#pragma once

#include "tests/suite/suite.h"
#include "os/window/window/window.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace tests {

	struct drop_seen {

		int32_t drops = 0;
		int32_t x = 0;
		int32_t y = 0;
		stock::list < stock::text > paths;

	};

	drop_seen drop_events ( const os::window* on, bool settle );

	void drop_paths_come_from_uri_lists ( check& report );

	void wayland_files_dropped_from_another_program ( check& report );

	void x11_files_dropped_from_another_program ( check& report );

	void drop_tests ( suite& into );

}