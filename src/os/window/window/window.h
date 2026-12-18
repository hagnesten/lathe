#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/window_events/window_events.h"
#include "os/window/monitors/monitors.h"
#include "os/window/window_input/window_input.h"

#define WINDOW_CENTERED ( -2147483647 - 1 )
#define WINDOW_MODAL_TIMER 0x4C41u
#define WINDOW_MODAL_TICK 1u
#define WINDOW_FIBER_STACK 1048576u

namespace os {

	struct window_options {

		const char* title = "Lathe";
		int32_t x = WINDOW_CENTERED;
		int32_t y = WINDOW_CENTERED;
		int32_t width = 1280;
		int32_t height = 720;
		bool resizable = true;
		bool decorated = true;
		bool visible = true;
		bool activate = true;
		bool focusable = true;
		bool behind = false;

	};

	struct window_native {

		void* module = nullptr;
		void* handle = nullptr;

	};

	struct window {

		void* handle = nullptr;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		uint32_t dpi = 96;
		float scale = 1.0f;
		uint64_t monitor_id = 0;
		uint32_t style = 0;
		uint32_t extended_style = 0;
		bool resizable = true;
		bool decorated = true;
		bool focusable = true;
		bool visible = false;
		bool focused = false;
		bool minimized = false;
		bool maximized = false;
		bool fullscreen = false;
		bool sizing = false;
		bool ready = false;
		int32_t saved_x = 0;
		int32_t saved_y = 0;
		int32_t saved_width = 0;
		int32_t saved_height = 0;
		uint32_t saved_style = 0;
		bool saved_maximized = false;
		window_input input;

	};

	struct window_system {

		void* caller_fiber = nullptr;
		void* pump_fiber = nullptr;
		bool converted = false;
		bool on_pump = false;
		bool yielded_inside = false;
		stock::list < window* > open;

	};

	struct window_state {

		window_system* system = nullptr;
		void* module = nullptr;
		uint16_t class_atom = 0;

	};

	extern window_state windows_now;

	window* window_open ( const window_options& options );

	void window_close ( window* closing );

	int32_t window_count ( );

	void window_pump ( );

	void window_place ( window* shown, bool activate, bool behind );

	void window_show ( window* shown, bool activate );

	void window_hide ( window* hidden );

	void window_move ( window* moved, int32_t x, int32_t y );

	void window_resize ( window* resized, int32_t width, int32_t height );

	void window_minimize ( window* minimized );

	void window_maximize ( window* maximized );

	void window_restore ( window* restored );

	void window_set_title ( window* titled, const char* title );

	stock::text window_title ( const window* titled );

	bool window_fullscreen ( window* filled, uint64_t monitor_id );

	void window_leave_fullscreen ( window* filled );

	monitor window_monitor ( const window* on );

	window_native window_native_handle ( const window* of );

	bool window_system_begin ( );

	void window_system_end ( );

	void* window_current_fiber ( );

	void window_yield ( );

	void window_read_client ( window* read );

	void window_outer_size ( const window* of, int32_t width, int32_t height, uint32_t style, int32_t& outer_width, int32_t& outer_height, int32_t& left, int32_t& top );

	void window_paint ( window* painted );

	void window_note_size ( window* sized, uint32_t kind, int32_t width, int32_t height );

	void window_note_move ( window* moved, int32_t x, int32_t y );

	void window_note_dpi ( window* changed, uint32_t dpi );

	void window_note_focus ( window* changed, bool focused );

	window* window_from_handle ( void* handle );

	void __stdcall window_pump_loop ( void* given );

	intptr_t __stdcall window_procedure ( void* handle, uint32_t message, uintptr_t wparam, intptr_t lparam );

}