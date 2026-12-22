#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "os/window/window_events/window_events.h"
#include "gui/game/stage/stage.h"
#include "gui/game/sheet/sheet.h"
#include "input/actions/actions.h"
#include "input/devices/devices.h"

#define INTERFACE_POLL 250000000ll

namespace play {

	void interface_event ( gui::stage& on, const os::event& got );

	void interface_key ( gui::stage& on, const os::event& got );

	void interface_settle ( gui::stage& on );

	void interface_style_load ( gui::stage& on, const stock::text& root, const stock::text& relative );

	void interface_style_want ( gui::stage& on, const stock::text& root, const stock::text& relative );

	bool interface_style_poll ( gui::stage& on, int64_t now );

	bool interface_style_read ( gui::stage& on );

	uint64_t interface_files_stamp ( const stock::list < stock::text >& paths );

	uint64_t interface_fonts_stamp ( const stock::list < stock::text >& paths );

	bool interface_fonts_load ( const stock::text& root, const gui::sheet& made, gui::stage_font* out, stock::text& why );

	void interface_steer ( gui::stage& on, const input::action_map& map, input::action_player& player, const input::device_frame& now, double seconds );

	void interface_strings_load ( gui::stage& on, const stock::text& root, const stock::text& folder, const stock::text& language );

	void interface_strings_want ( gui::stage& on, const stock::text& root, const stock::text& folder, const stock::text& language );

	uint64_t interface_strings_stamp ( const gui::stage& on );

	bool interface_strings_poll ( gui::stage& on, int64_t now );

	bool interface_strings_file ( const stock::text& name );

}