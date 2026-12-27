#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/window_events/window_events.h"
#include "os/window/monitors/monitors.h"
#include "os/window/window_input/window_input.h"
#include "os/window/listening/listening.h"
#include "os/window/telling/telling.h"

#define WINDOW_CENTERED ( -2147483647 - 1 )
#define WINDOW_MODAL_TIMER 0x4C41u
#define WINDOW_MODAL_TICK 1u
#define WINDOW_FIBER_STACK 1048576u
#define WINDOW_SIZE_RESTORED 0u
#define WINDOW_SIZE_MINIMIZED 1u
#define WINDOW_SIZE_MAXIMIZED 2u

namespace os {

	enum class present_route : uint8_t {

		NONE,
		COPIED,
		SHARED

	};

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
		bool own_frame = false;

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
		bool clipboard_watched = false;
		int32_t saved_x = 0;
		int32_t saved_y = 0;
		int32_t saved_width = 0;
		int32_t saved_height = 0;
		uint32_t saved_style = 0;
		bool saved_maximized = false;
		bool own_frame = false;
		int32_t asked_x = 0;
		int32_t asked_y = 0;
		int32_t asked_width = 0;
		int32_t asked_height = 0;
		int32_t held_x = 0;
		int32_t held_y = 0;
		int32_t held_width = 0;
		int32_t held_height = 0;
		int64_t place_until = 0;
		int64_t size_until = 0;
		bool place_held = false;
		bool size_held = false;
		int32_t caption = 0;
		stock::list < int32_t > caption_holes;
		void* icon_big = nullptr;
		void* icon_small = nullptr;
		void* presenter = nullptr;
		present_route route = present_route::NONE;
		window_input input;
		telling_desk* telling = nullptr;

	};

	struct window_system {

		void* caller_fiber = nullptr;
		void* pump_fiber = nullptr;
		bool converted = false;
		bool on_pump = false;
		bool yielded_inside = false;
		stock::list < window* > open;
		listener heard;
		uint32_t thread = 0;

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

	void window_breathe ( );

	void window_wait ( int64_t until );

	void window_take_heard ( window_system& system, int64_t began );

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

	bool window_system_available ( );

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

	void window_caption ( window* on, int32_t height, const int32_t* holes, int32_t count );

	void window_frame_look ( window* on, bool dark, const float* border );

	bool window_set_icon ( window* on, const uint32_t* big, int32_t big_size, const uint32_t* small, int32_t small_size );

	void* window_icon_make ( const uint32_t* pixels, int32_t size );

	int32_t window_frame_thickness ( const window* of );

	intptr_t window_hit ( window* on, int32_t screen_x, int32_t screen_y );

	void window_system_menu ( window* on, int32_t screen_x, int32_t screen_y );

	bool window_present ( window* on, const uint32_t* pixels, int32_t width, int32_t height );

	bool window_present_readable ( );

	bool window_present_trial ( const uint32_t* pixels, int32_t width, int32_t height, bool shared, stock::list < uint32_t >& back, present_route& used );

	void __stdcall window_pump_loop ( void* given );

	intptr_t __stdcall window_procedure ( void* handle, uint32_t message, uintptr_t wparam, intptr_t lparam );

}