#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "graphics/canvas/canvas.h"
#include "gpu/device/device.h"
#include "workshop/shell/shell.h"
#include "program/doing/doing.h"
#include "code/live/watch/watch.h"
#include "os/window/window/window.h"

#define EDITING_TICK 16666667ll
#define EDITING_ICON_BIG 32
#define EDITING_ICON_SMALL 16
#define EDITING_APPEARANCE "appearance.lines"
#define EDITING_CATCH_UP 5
#define EDITING_TWICE 450000000ll
#define EDITING_TWICE_REACH 4.0f
#define EDITING_ZOOM_SAME 100
#define EDITING_ZOOM_LEAST 50
#define EDITING_ZOOM_MOST 200

namespace program {

	struct editing_picture {

		workshop::shell* made = nullptr;

	};

	int32_t editing_run ( const stock::list < stock::text >& arguments );

	bool editing_controls ( workshop::shell& made, const char* path, stock::writer& out );

	bool editing_arrange ( doing_state& state, workshop::shell& made, const char* workspace, bool window, stock::writer& out );

	void editing_demo ( doing_state& state, workshop::shell& made );

	void editing_set ( workshop::shell& made, uint64_t id, const char* field, const char* values );

	bool editing_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void editing_paint ( workshop::shell& made, graphics::canvas& paint );

	int32_t editing_shot ( doing_state& state, workshop::shell& made, const char* path, int32_t width, int32_t height, bool reference );

	int32_t editing_window ( doing_state& state, workshop::shell& made, int32_t frames );

	void editing_start_page ( workshop::shell& made );

	void editing_chrome ( workshop::shell& made, os::window* shown, bool& quit );

	void editing_theme ( workshop::shell& made, const stock::list < stock::text >& arguments, bool shot );

	bool editing_theme_file ( stock::text& out );

	int32_t editing_theme_read ( const stock::text& path );

	bool editing_theme_keep ( const stock::text& path, int32_t mode );

	bool editing_open_choice ( doing_state& state, workshop::shell& made );

	bool editing_watch ( doing_state& state, code::live_watch& watch );

	void editing_swap ( doing_state& state, workshop::shell& made, code::live_watch& watch );

}