#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/window/window_events/window_events.h"
#include "gui/game/stage/stage.h"

namespace play {

	void interface_event ( gui::stage& on, const os::event& got );

	void interface_key ( gui::stage& on, const os::event& got );

	void interface_settle ( gui::stage& on );

}