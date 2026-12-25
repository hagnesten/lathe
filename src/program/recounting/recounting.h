#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gui/game/narrating/narrating.h"
#include "os/window/telling/telling.h"

namespace program {

	os::told_kind recounting_kind ( gui::narrated_role role );

	void recounting_tree ( const gui::stage& on, stock::list < os::told >& out );

	gui::stage_wish recounting_wish ( const os::told_act& act );

	void recounting_begin ( os::telling_desk* desk, gui::stage& on );

	void recounting_end ( os::telling_desk* desk, const gui::stage& on );

}