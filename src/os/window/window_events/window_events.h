#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/keys/keys.h"

#define WINDOW_MODIFIER_SHIFT 0x01u
#define WINDOW_MODIFIER_CONTROL 0x02u
#define WINDOW_MODIFIER_ALT 0x04u
#define WINDOW_MODIFIER_META 0x08u
#define WINDOW_MODIFIER_CAPS_LOCK 0x10u
#define WINDOW_MODIFIER_NUM_LOCK 0x20u
#define EVENT_CLOCK_SLACK 1000000000ll

namespace os {

	struct window;

	enum class event_kind : int32_t {

		NONE,
		CLOSE_REQUESTED,
		RESIZED,
		MOVED,
		FOCUS_GAINED,
		FOCUS_LOST,
		MINIMIZED,
		MAXIMIZED,
		RESTORED,
		DPI_CHANGED,
		MONITORS_CHANGED,
		MONITOR_CHANGED,
		KEY_DOWN,
		KEY_UP,
		TEXT,
		COMPOSITION_STARTED,
		COMPOSITION_UPDATED,
		COMPOSITION_COMMITTED,
		COMPOSITION_ENDED,
		MOUSE_MOVED,
		MOUSE_MOTION,
		MOUSE_DOWN,
		MOUSE_UP,
		MOUSE_WHEEL,
		MOUSE_ENTERED,
		MOUSE_LEFT,
		FILES_DROPPED,
		APPEARANCE_CHANGED,
		CLIPBOARD_CHANGED,
		CONTACT_DOWN,
		CONTACT_MOVED,
		CONTACT_UP,
		CONTACT_CANCELED,
		COUNT

	};

	enum class mouse_button : int32_t {

		LEFT,
		RIGHT,
		MIDDLE,
		BACK,
		FORWARD,
		COUNT

	};

	enum class contact_tool : uint8_t {

		FINGER,
		PEN,
		ERASER

	};

	struct contact {

		uint32_t id = 0;
		contact_tool tool = contact_tool::FINGER;
		bool down = false;
		bool barrel = false;
		float x = 0.0f;
		float y = 0.0f;
		float pressure = 0.0f;
		float tilt_x = 0.0f;
		float tilt_y = 0.0f;
		float twist = 0.0f;

	};

	struct event {
		event_kind kind = event_kind::NONE;
		window* from = nullptr;
		int64_t time = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		float scale = 1.0f;
		key pressed = key::NONE;
		bool repeat = false;
		uint32_t modifiers = 0;
		uint32_t code = 0;
		mouse_button button = mouse_button::LEFT;
		float delta_x = 0.0f;
		float delta_y = 0.0f;
		int32_t text_from = 0;
		int32_t text_size = 0;
		int32_t count = 0;
		int32_t caret = 0;
		bool fed = false;
		bool touched = false;
		contact touch;

	};

	struct event_queue {

		stock::list < event > events;
		stock::list < char > texts;
		int32_t read_at = 0;

	};

	struct event_clock {

		int64_t least = 0;
		bool known = false;

	};

	struct event_state {

		event_queue* queue = nullptr;
		event_clock clock;
		int64_t heard = 0;

	};

	extern event_state events_now;

	struct event_moment {

		explicit event_moment ( int64_t time );

		~event_moment ( );

		event_moment ( const event_moment& ) = delete;

		event_moment& operator = ( const event_moment& ) = delete;

	};

	int64_t event_time ( event_clock& of, uint32_t milliseconds, int64_t now );

	void events_begin ( );

	void events_end ( );

	void events_settle ( );

	void events_forget ( const window* from );

	int32_t events_waiting ( );

	event event_make ( window* from, event_kind kind );

	void event_push ( const event& made );

	event* event_last ( );

	void event_keep ( event& into, const char* letters, int32_t amount );

	bool event_next ( event& out );

	const char* event_text ( const event& of );

	void event_texts ( const event& of, stock::list < stock::text >& out );

	const char* event_kind_name ( event_kind kind );

}