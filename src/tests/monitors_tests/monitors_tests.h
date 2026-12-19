#pragma once

#include "tests/suite/suite.h"
#include "os/window/window/window.h"
#include "os/window/monitors/monitors.h"

#define MONITORS_TESTS_WAIT 2000000000ll

namespace tests {

	int32_t monitors_events ( const os::window* on, os::event_kind kind, int32_t rounds );

	int32_t monitors_wait ( const os::window* on, os::event_kind kind );

	const os::monitor* monitors_named ( const stock::list < os::monitor >& all, const char* name );

	void monitors_pick_the_nearest_and_clip_work_areas ( check& report );

	void wayland_monitors_list_every_output ( check& report );

	void x11_monitors_come_from_randr_with_work_areas_and_scales ( check& report );

	void monitors_tests ( suite& into );

}