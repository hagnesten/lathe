#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"
#include "os/window/keymaps/keymaps.h"
#include "os/window/window/window.h"
#include "os/window/monitors/monitors.h"

#if defined ( __linux__ )

#define WAYLAND_DISPLAY_OBJECT 1u
#define WAYLAND_HEADER 8
#define WAYLAND_MESSAGE_MOST 4096
#define WAYLAND_FILES_MOST 28
#define WAYLAND_READ_ROOM 65536
#define WAYLAND_CONTROL_WORDS 64
#define WAYLAND_ROUND_WAIT 2000000000ll
#define WAYLAND_BUFFER_WAIT 100000000ll
#define WAYLAND_VIEW_BUFFERS 3
#define WAYLAND_FORMAT_XRGB 1u
#define WAYLAND_SEAT_POINTER 1u
#define WAYLAND_SEAT_KEYBOARD 2u
#define WAYLAND_KEYMAP_XKB 1u
#define WAYLAND_KEYMAP_MOST 4194304
#define WAYLAND_STATE_MAXIMIZED 1u
#define WAYLAND_STATE_FULLSCREEN 2u
#define WAYLAND_AXIS_STEP 10.0f
#define WAYLAND_BUTTON_LEFT 0x110u
#define WAYLAND_BUTTON_RIGHT 0x111u
#define WAYLAND_BUTTON_MIDDLE 0x112u
#define WAYLAND_BUTTON_SIDE 0x113u
#define WAYLAND_BUTTON_EXTRA 0x114u
#define WAYLAND_OFF "LATHE_NO_WAYLAND"
#define WAYLAND_APP "lathe"
#define WAYLAND_COMPOSITOR_MOST 6u
#define WAYLAND_SEAT_MOST 5u
#define WAYLAND_OUTPUT_MOST 4u
#define WAYLAND_SHAPES_DEFAULT 1u
#define WAYLAND_EDGE 6
#define WAYLAND_EDGE_TOP 1u
#define WAYLAND_EDGE_BOTTOM 2u
#define WAYLAND_EDGE_LEFT 4u
#define WAYLAND_EDGE_RIGHT 8u
#define WAYLAND_SHAPES 13
#define WAYLAND_SERVER_FIRST 0xFF000000u
#define WAYLAND_DATA_MOST 3u
#define WAYLAND_ICON_SIZES 2

namespace os {

	enum class wayland_kind : uint8_t {

		NONE,
		DISPLAY,
		REGISTRY,
		CALLBACK,
		COMPOSITOR,
		SHM,
		POOL,
		BUFFER,
		SURFACE,
		SEAT,
		POINTER,
		KEYBOARD,
		OUTPUT,
		WM_BASE,
		XDG_SURFACE,
		TOPLEVEL,
		SHAPES,
		SHAPE_DEVICE,
		DATA_MANAGER,
		DATA_DEVICE,
		DATA_SOURCE,
		DATA_OFFER,
		VIEWPORTER,
		VIEWPORT,
		FRACTIONS,
		FRACTION,
		ICONS,
		ICON,
		TEXT_MANAGER,
		TEXT_INPUT,
		XDG_OUTPUTS,
		XDG_OUTPUT,
		PRIMARY_MANAGER,
		PRIMARY_DEVICE,
		PRIMARY_SOURCE,
		PRIMARY_OFFER,
		TOUCH,
		TABLETS,
		TABLET_SEAT,
		RELATIVES,
		RELATIVE,
		CONSTRAINTS,
		LOCKED

	};

	struct wayland_typing {

		uint32_t manager = 0;
		uint32_t input = 0;
		uint32_t surface = 0;
		uint32_t commits = 0;
		bool enabled = false;
		stock::text preedit;
		int32_t preedit_cursor = -1;
		stock::text commit;
		int32_t area [ 4 ] = { };

	};

	struct wayland_output {

		uint32_t id = 0;
		uint32_t name = 0;
		uint32_t version = 0;
		uint32_t xdg = 0;
		int32_t scale = 1;
		int32_t width = 0;
		int32_t height = 0;
		int32_t refresh = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t transform = 0;
		int32_t logical_x = 0;
		int32_t logical_y = 0;
		int32_t logical_width = 0;
		int32_t logical_height = 0;
		bool placed = false;
		bool done = false;
		char label [ 32 ] = { };

	};

	struct wayland_offer {

		uint32_t id = 0;
		uint32_t kinds = 0;
		bool dragged = false;
		bool primary = false;
		bool files = false;
		uint32_t actions = 0;
		uint32_t action = 0;

	};

	struct wayland_buffer {

		uint32_t id = 0;
		uint8_t* bytes = nullptr;
		int64_t size = 0;
		int32_t width = 0;
		int32_t height = 0;
		bool busy = false;

	};

	struct wayland_view {

		window* owner = nullptr;
		uint32_t surface = 0;
		uint32_t role = 0;
		uint32_t toplevel = 0;
		bool configured = false;
		int32_t offered_width = 0;
		int32_t offered_height = 0;
		uint32_t states = 0;
		int32_t turn = 0;
		stock::text title;
		wayland_buffer buffers [ WAYLAND_VIEW_BUFFERS ];
		uint32_t viewport = 0;
		uint32_t fraction = 0;
		int32_t preferred = 0;
		int32_t buffer_hint = 0;
		int32_t buffer_scale = 1;
		int32_t logical_width = 0;
		int32_t logical_height = 0;
		int32_t destination_width = 0;
		int32_t destination_height = 0;
		stock::list < uint32_t > outputs;
		uint32_t icon = 0;
		int32_t icon_sizes [ WAYLAND_ICON_SIZES ] = { };
		wayland_buffer icon_buffers [ WAYLAND_ICON_SIZES ];
		stock::list < uint32_t > icon_pixels;

	};

	struct wayland_global {

		uint32_t name = 0;
		uint32_t version = 0;
		stock::text interface;

	};

	struct wayland_finger {

		uint32_t id = 0;
		uint32_t surface = 0;
		float x = 0.0f;
		float y = 0.0f;

	};

	struct wayland_tool {

		uint32_t id = 0;
		uint32_t type = 0;
		uint32_t surface = 0;
		bool pressed = false;
		bool lands = false;
		bool lifts = false;
		bool away = false;
		contact now;

	};

	struct wayland_hold {

		uint32_t relatives = 0;
		uint32_t constraints = 0;
		uint32_t relative = 0;
		uint32_t locked = 0;
		uint32_t surface = 0;

	};

	struct wayland_link {

		int32_t socket = -1;
		bool broken = false;
		uint32_t next_id = 2;
		stock::list < uint8_t > out;
		stock::list < int32_t > out_files;
		stock::list < uint8_t > in;
		stock::list < int32_t > in_files;
		stock::list < uint8_t > kinds;
		stock::list < wayland_global > globals;
		uint32_t registry = 0;
		uint32_t compositor = 0;
		uint32_t compositor_version = 0;
		uint32_t shm = 0;
		uint32_t seat = 0;
		uint32_t pointer = 0;
		uint32_t keyboard = 0;
		uint32_t wm = 0;
		uint32_t viewporter = 0;
		uint32_t fractions = 0;
		uint32_t icons = 0;
		wayland_typing typing;
		float scale_seen = 0.0f;
		stock::list < wayland_output > outputs;
		uint32_t xdg_outputs = 0;
		bool outputs_ready = false;
		bool monitors_changed = false;
		uint32_t shapes = 0;
		uint32_t shape_device = 0;
		uint32_t data_manager = 0;
		uint32_t data_device = 0;
		uint32_t source = 0;
		uint32_t selection = 0;
		uint32_t input_serial = 0;
		stock::list < wayland_offer > offers;
		uint32_t data_version = 0;
		uint32_t drop_offer = 0;
		uint32_t drop_surface = 0;
		uint32_t drop_serial = 0;
		int32_t drop_x = 0;
		int32_t drop_y = 0;
		uint32_t primary_manager = 0;
		uint32_t primary_device = 0;
		uint32_t primary_source = 0;
		uint32_t primary_selection = 0;
		uint32_t seat_abilities = 0;
		uint32_t round = 0;
		bool round_done = false;
		keymap keys;
		uint32_t modifiers = 0;
		int32_t repeat_rate = 25;
		int32_t repeat_delay = 600;
		uint32_t repeat_code = 0;
		int64_t repeat_next = 0;
		uint32_t keyboard_focus = 0;
		uint32_t pointer_focus = 0;
		uint32_t pointer_serial = 0;
		int32_t pointer_x = 0;
		int32_t pointer_y = 0;
		uint32_t touch = 0;
		uint32_t tablets = 0;
		stock::list < wayland_finger > fingers;
		stock::list < wayland_tool > tools;
		wayland_hold hold;
		stock::list < wayland_view* > views;
		stock::text problem;

	};

	extern const uint32_t wayland_shapes [ WAYLAND_SHAPES ];

	bool wayland_place ( stock::text& path );

	bool wayland_available ( );

	bool wayland_connect ( wayland_link& link, stock::text& why );

	void wayland_disconnect ( wayland_link& link );

	int64_t wayland_send ( int32_t socket, const uint8_t* bytes, int64_t size, const int32_t* files, int32_t count );

	int64_t wayland_receive ( int32_t socket, uint8_t* into, int64_t room, stock::list < int32_t >& files );

	int32_t wayland_memory ( int64_t size );

	uint32_t wayland_new ( wayland_link& link, wayland_kind kind );

	wayland_kind wayland_kind_of ( const wayland_link& link, uint32_t id );

	int32_t wayland_begin ( wayland_link& link, uint32_t object, uint32_t opcode );

	void wayland_put ( stock::list < uint8_t >& out, uint32_t value );

	void wayland_put_text ( stock::list < uint8_t >& out, const char* letters, int32_t size );

	void wayland_end ( stock::list < uint8_t >& out, int32_t at );

	uint32_t wayland_get ( const uint8_t* body, int32_t size, int32_t& at );

	stock::text wayland_get_text ( const uint8_t* body, int32_t size, int32_t& at );

	bool wayland_flush ( wayland_link& link );

	bool wayland_read ( wayland_link& link, int64_t nanoseconds );

	void wayland_dispatch ( wayland_link& link );

	bool wayland_roundtrip ( wayland_link& link );

	uint32_t wayland_bind ( wayland_link& link, const char* interface, uint32_t most, wayland_kind kind, uint32_t& version );

	void wayland_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_seat_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_pointer_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size );

	bool wayland_grab ( wayland_link& link, window* on );

	void wayland_keyboard_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_keymap ( wayland_link& link, uint32_t format, int64_t size );

	void wayland_key ( wayland_link& link, uint32_t code, bool down );

	void wayland_role_event ( wayland_link& link, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	wayland_view* wayland_view_of ( const wayland_link& link, uint32_t surface );

	window* wayland_window_of ( const wayland_link& link, uint32_t surface );

	window* wayland_window_open ( wayland_link& link, const window_options& options );

	void wayland_window_close ( wayland_link& link, window* closing );

	void wayland_window_show ( wayland_link& link, window* shown );

	void wayland_window_hide ( wayland_link& link, window* hidden );

	void wayland_window_title ( wayland_link& link, window* titled, const char* title );

	void wayland_window_state ( wayland_link& link, window* on, uint32_t opcode );

	bool wayland_window_present ( wayland_link& link, window* on, const uint32_t* pixels, int32_t width, int32_t height );

	bool wayland_buffer_make ( wayland_link& link, wayland_buffer& buffer, int32_t width, int32_t height, uint32_t format );

	void wayland_buffer_drop ( wayland_link& link, wayland_buffer& buffer );

	void wayland_pump ( wayland_link& link );

	void wayland_apply_cursor ( wayland_link& link, window* on );

}

#endif