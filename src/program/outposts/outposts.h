#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/surfaces/surfaces.h"
#include "graphics/canvas/canvas.h"
#include "graphics/noticing/noticing.h"
#include "os/window/monitors/monitors.h"
#include "os/window/window/window.h"
#include "workshop/docking/docking.h"
#include "workshop/shell/shell.h"
#include "os/window/cursors/cursors.h"

#define OUTPOSTS_ICON_BIG 32
#define OUTPOSTS_ICON_SMALL 16

namespace program {

	struct outpost {

		uint32_t key = 0;
		os::window* shown = nullptr;
		gpu::surface screen;
		graphics::canvas paint;
		workshop::dock_box asked;
		stock::text title;
		int32_t cursor = -1;
		bool dark = false;
		bool looked = false;

	};

	struct outposts {

		stock::list < outpost* > open;
		const os::window* over = nullptr;

	};

	workshop::dock_box outposts_fit ( const workshop::dock_box& wanted, const stock::list < os::monitor >& monitors );

	stock::text outposts_title ( const workshop::dock_layout& layout, int32_t window );

	int32_t outposts_window ( const workshop::dock_layout& layout, uint32_t key );

	outpost* outposts_of ( const outposts& kept, const os::window* shown );

	os::window* outposts_keyed ( const outposts& kept, uint32_t key, os::window* main );

	os::window* outposts_focused ( const outposts& kept, os::window* main );

	os::window* outposts_showing ( const outposts& kept, const workshop::shell& made, int32_t view, os::window* main );

	bool outposts_open ( outposts& kept, workshop::shell& made, gpu::device on, int32_t window, bool quiet );

	void outposts_close ( outpost* closing, gpu::device on );

	void outposts_follow ( outposts& kept, workshop::shell& made, gpu::device on, bool quiet );

	os::cursor_shape outposts_cursor ( int32_t cursor );

	void outposts_place ( outpost& one, workshop::shell& made );

	bool outposts_event ( outposts& kept, workshop::shell& made, const os::window* main, bool held, os::event& got );

	void outposts_point ( const outposts& kept, const workshop::shell& made, const os::window* main, bool held, os::event& got );

	graphics::canvas_mark outposts_mark ( const outposts& kept, const graphics::canvas& paint );

	void outposts_draw ( outposts& kept, workshop::shell& made, gpu::device on, gpu::commands list );

	void outposts_paint ( workshop::shell& made, const workshop::shell_window& area, graphics::canvas& paint );

	int32_t outposts_reload ( outposts& kept, const stock::text& path );

	void outposts_stop ( outposts& kept, gpu::device on );

}