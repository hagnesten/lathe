#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/window/keys/keys.h"
#include "os/window/cursors/cursors.h"
#include "os/window/window_events/window_events.h"
#include "os/window/compose/compose.h"
#include "os/window/touching/touching.h"

#define WINDOW_DRIFT_MOST 1000000.0

namespace os {

	struct window;

	typedef int32_t ( *window_ime_read ) ( void* context, uint32_t which, void* out, uint32_t size );

	struct window_ime_source {

		window_ime_read read = nullptr;

	};

	extern window_ime_source window_ime_now;

	struct window_input {

		bool keys [ static_cast < int32_t > ( key::COUNT ) ] = { };
		uint32_t buttons = 0;
		int32_t mouse_x = 0;
		int32_t mouse_y = 0;
		bool mouse_inside = false;
		float wheel_x = 0.0f;
		float wheel_y = 0.0f;
		int32_t motion_x = 0;
		int32_t motion_y = 0;
		double drift_x = 0.0;
		double drift_y = 0.0;
		int32_t raw_x = 0;
		int32_t raw_y = 0;
		bool raw_absolute = false;
		bool raw_registered = false;
		uint32_t high_surrogate = 0;
		bool capture_wanted = false;
		bool capture_applied = false;
		int32_t held_x = 0;
		int32_t held_y = 0;
		bool text_enabled = true;
		bool composing = false;
		compose_state compose;
		cursor_shape shape = cursor_shape::ARROW;
		cursor* custom = nullptr;
		touching touch;

	};

	bool key_down ( const window* on, key which );

	void window_hold_key ( window* on, key which, bool down );

	uint32_t key_modifiers ( const window* on );

	bool mouse_down ( const window* on, mouse_button which );

	void window_hold_button ( window* on, mouse_button which, bool down );

	void window_capture_mouse ( window* on, bool capture );

	void window_text_input ( window* on, bool enabled );

	void window_text_area ( window* on, int32_t x, int32_t y, int32_t width, int32_t height );

	bool window_input_message ( window* on, uint32_t message, uintptr_t wparam, intptr_t lparam, intptr_t& result );

	bool window_alt_graph_follows ( window* on, uint32_t message );

	void window_note_key ( window* on, key which, bool down, uint32_t code );

	void window_note_unit ( window* on, uint32_t unit );

	void window_note_code_point ( window* on, uint32_t code );

	void window_note_keysym ( window* on, uint32_t keysym, bool typing );

	void window_note_composition ( window* on, intptr_t flags );

	void window_note_mouse_move ( window* on, int32_t x, int32_t y );

	void window_note_mouse_left ( window* on );

	void window_note_button ( window* on, mouse_button which, bool down, int32_t x, int32_t y );

	void window_note_wheel ( window* on, float steps_x, float steps_y, int32_t x, int32_t y );

	void window_note_motion ( window* on, int32_t delta_x, int32_t delta_y );

	void window_note_drift ( window* on, double x, double y );

	void window_note_raw ( window* on, intptr_t raw );

	void window_note_travel ( window* on, int32_t x, int32_t y, bool absolute, bool whole );

	void window_heard_button ( window* on, mouse_button which, bool down, int32_t x, int32_t y );

	void window_note_files ( window* on, void* drop );

	void window_note_paths ( window* on, int32_t x, int32_t y, const stock::list < stock::text >& paths );

	void window_release_input ( window* on );

	void window_apply_capture ( window* on );

	void window_register_raw ( window* on, bool wanted );

	void window_input_frame ( window* on );

	uint32_t window_modifiers_now ( const window* on );

	stock::text window_composition_text ( void* context, uint32_t which );

	int32_t window_ime_read_system ( void* context, uint32_t which, void* out, uint32_t size );

	int32_t window_ime_read_now ( void* context, uint32_t which, void* out, uint32_t size );

}