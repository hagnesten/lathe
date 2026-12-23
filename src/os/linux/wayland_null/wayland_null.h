#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"
#include "os/linux/wayland/wayland.h"
#include "os/threading/threads/threads.h"

#if defined ( __linux__ )

#define WAYLAND_NULL_SOCKET "wayland-null"
#define WAYLAND_NULL_CLIENTS 4
#define WAYLAND_NULL_TICK 5000000ll
#define WAYLAND_NULL_ROOM 65536
#define WAYLAND_NULL_OBJECTS_MOST 1048576u
#define WAYLAND_NULL_WIDTH 1920
#define WAYLAND_NULL_HEIGHT 1080
#define WAYLAND_NULL_SHIFT 42u
#define WAYLAND_NULL_WAIT 2000000000ll
#define WAYLAND_NULL_OFFER 1
#define WAYLAND_NULL_CLOSE 2
#define WAYLAND_NULL_KEY 3
#define WAYLAND_NULL_POINT 4
#define WAYLAND_NULL_BUTTON 5
#define WAYLAND_NULL_WHEEL 6
#define WAYLAND_NULL_SELECT 7
#define WAYLAND_NULL_PASTE 8
#define WAYLAND_NULL_SCALE 9
#define WAYLAND_NULL_GLOBALS 15
#define WAYLAND_NULL_OUTPUT_GLOBAL 5u
#define WAYLAND_NULL_OUTPUT_FIRST 100u
#define WAYLAND_NULL_VIEWPORTER 0x40u
#define WAYLAND_NULL_FRACTIONS 0x80u
#define WAYLAND_NULL_ICONS 0x100u
#define WAYLAND_NULL_TYPING 0x200u
#define WAYLAND_NULL_XDG_OUTPUTS 0x400u
#define WAYLAND_NULL_PREEDIT 10
#define WAYLAND_NULL_COMMIT_TEXT 11
#define WAYLAND_NULL_OUTPUT 12
#define WAYLAND_NULL_OUTPUT_GONE 13
#define WAYLAND_NULL_ENTER 14
#define WAYLAND_NULL_PRIMARY_SELECT 15
#define WAYLAND_NULL_PRIMARY_PASTE 16
#define WAYLAND_NULL_PRIMARY 0x800u
#define WAYLAND_NULL_DRAG 17
#define WAYLAND_NULL_DRAG_MOVE 18
#define WAYLAND_NULL_DRAG_DROP 19
#define WAYLAND_NULL_DRAG_LEAVE 20
#define WAYLAND_NULL_FINGER 21
#define WAYLAND_NULL_STYLUS 22
#define WAYLAND_NULL_TURN 23
#define WAYLAND_NULL_TOOL 0xFF800000u

namespace os {

	struct wayland_null_output {

		uint32_t name = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t fraction = 120;
		int32_t whole = 1;
		stock::text label;

	};

	struct wayland_null_bound {

		uint32_t id = 0;
		uint32_t name = 0;
		uint32_t xdg = 0;
		uint32_t version = 0;

	};

	struct wayland_null_icon {

		uint32_t id = 0;
		stock::list < uint32_t > buffers;

	};

	struct wayland_null_source {

		uint32_t id = 0;
		stock::list < stock::text > kinds;

	};

	struct wayland_null_pool {

		uint32_t id = 0;
		uint8_t* bytes = nullptr;
		int64_t size = 0;

	};

	struct wayland_null_buffer {

		uint32_t id = 0;
		uint32_t pool = 0;
		int32_t offset = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t stride = 0;

	};

	struct wayland_null_surface {

		uint32_t id = 0;
		uint32_t role = 0;
		uint32_t toplevel = 0;
		uint32_t pending = 0;
		bool attached = false;
		bool configured = false;
		uint32_t serial = 0;
		bool acked = false;
		int32_t width = 0;
		int32_t height = 0;
		int32_t commits = 0;
		int32_t moves = 0;
		int32_t resizes = 0;
		stock::list < uint32_t > pixels;
		stock::text title;
		uint32_t viewport = 0;
		uint32_t fraction = 0;
		int32_t buffer_scale = 1;
		int32_t destination_width = 0;
		int32_t destination_height = 0;
		bool entered = false;
		uint32_t on_output = 0;
		bool icon_waiting = false;
		int32_t icon_next_size = 0;
		stock::list < uint32_t > icon_next;
		int32_t icon_size = 0;
		stock::list < uint32_t > icon;

	};

	struct wayland_null_client {

		int32_t socket = -1;
		stock::list < uint8_t > in;
		stock::list < int32_t > files;
		stock::list < uint8_t > out;
		stock::list < int32_t > out_files;
		stock::list < uint8_t > kinds;
		stock::list < wayland_null_pool > pools;
		stock::list < wayland_null_buffer > buffers;
		stock::list < wayland_null_surface > surfaces;
		uint32_t pointer = 0;
		uint32_t keyboard = 0;
		uint32_t touch = 0;
		uint32_t tool = 0;
		uint32_t relative = 0;
		uint32_t locked = 0;
		uint32_t keyboard_focus = 0;
		uint32_t pointer_focus = 0;
		uint32_t serial = 1;
		uint32_t modifiers = 0;
		uint32_t data_device = 0;
		uint32_t next_offer = WAYLAND_SERVER_FIRST;
		uint32_t compositor_version = 0;
		stock::list < wayland_null_source > sources;
		stock::list < uint32_t > offers;
		stock::list < wayland_null_bound > outputs;
		uint32_t registry = 0;
		uint32_t primary_device = 0;
		stock::list < wayland_null_source > primary_sources;
		stock::list < uint32_t > primary_offers;
		stock::list < wayland_null_icon > icons;
		uint32_t text_input = 0;
		bool text_enabled = false;
		bool text_asked = false;
		uint32_t text_commits = 0;
		int32_t text_area [ 4 ] = { };
		int32_t text_asked_area [ 4 ] = { };

	};

	struct wayland_null_order {

		int32_t kind = 0;
		uint32_t surface = 0;
		int32_t first = 0;
		int32_t second = 0;
		int32_t third = 0;
		int32_t fourth = 0;
		int32_t fifth = 0;
		stock::text words;

	};

	struct wayland_null_selection {

		int32_t socket = -1;
		uint32_t source = 0;
		bool ours = false;
		stock::list < stock::text > kinds;
		stock::text words;

	};

	struct wayland_null_drag {

		int32_t socket = -1;
		uint32_t offer = 0;
		uint32_t surface = 0;
		uint32_t source_actions = 0;
		stock::text words;
		stock::text accepted;
		bool answered = false;
		uint32_t actions = 0;
		uint32_t action = 0;
		int32_t receives = 0;
		bool finished = false;
		bool gone = false;

	};

	struct wayland_null_server {

		int32_t listener = -1;
		int32_t wake = -1;
		bool bound = false;
		stock::text path;
		stock::text kept_display;
		bool had_display = false;
		thread worker;
		stock::spin lock;
		stock::list < wayland_null_client > clients;
		stock::list < wayland_null_order > orders;
		wayland_null_selection selection;
		wayland_null_selection primary;
		wayland_null_drag drag;
		int32_t fraction = 120;
		int32_t output_scale = 1;
		uint32_t hidden = 0;
		stock::list < wayland_null_output > outputs;
		uint32_t next_output = WAYLAND_NULL_OUTPUT_FIRST;
		stock::atomic < int32_t > leaving;
		stock::atomic < int64_t > asked;
		stock::atomic < int64_t > done;

	};

	struct wayland_null_place {

		wayland_null_server* server = nullptr;

	};

	extern wayland_null_place wayland_null_now;

	extern const char* const wayland_null_keymap;

	bool wayland_null_start ( const stock::text& folder );

	void wayland_null_stop ( );

	void wayland_null_release ( wayland_null_server* server );

	void wayland_null_thread ( void* given );

	void wayland_null_accept ( wayland_null_server& server );

	bool wayland_null_read ( wayland_null_server& server, wayland_null_client& client );

	void wayland_null_request ( wayland_null_server& server, wayland_null_client& client, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_null_data ( wayland_null_server& server, wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_null_select ( wayland_null_server& server, int32_t socket, uint32_t source, const stock::list < stock::text >& kinds, const stock::text& words, bool ours );

	void wayland_null_offer_send ( wayland_null_server& server, wayland_null_client& client );

	void wayland_null_receive ( wayland_null_server& server, const stock::text& kind, int32_t file );

	wayland_null_client* wayland_null_client_of ( wayland_null_server& server, int32_t socket );

	void wayland_null_object ( wayland_null_client& client, uint32_t id, wayland_kind kind );

	wayland_kind wayland_null_kind ( const wayland_null_client& client, uint32_t id );

	int32_t wayland_null_begin ( wayland_null_client& client, uint32_t object, uint32_t opcode );

	void wayland_null_bind ( wayland_null_server& server, wayland_null_client& client, uint32_t name, uint32_t version, uint32_t id );

	void wayland_null_scale_request ( wayland_null_server& server, wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_null_scale_send ( wayland_null_server& server, wayland_null_client& client );

	void wayland_null_icon_request ( wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size );

	bool wayland_null_buffer_read ( const wayland_null_client& client, uint32_t id, stock::list < uint32_t >& out, int32_t& width, int32_t& height );

	void wayland_null_text_request ( wayland_null_client& client, wayland_kind kind, uint32_t opcode, const uint8_t* body, int32_t size );

	void wayland_null_text_send ( wayland_null_client& client, const wayland_null_order& order );

	void wayland_null_commit ( wayland_null_server& server, wayland_null_client& client, wayland_null_surface& surface );

	void wayland_null_configure ( wayland_null_client& client, wayland_null_surface& surface, int32_t width, int32_t height, uint32_t states );

	void wayland_null_keyboard ( wayland_null_client& client );

	void wayland_null_order_run ( wayland_null_server& server, const wayland_null_order& order );

	void wayland_null_flush ( wayland_null_client& client );

	void wayland_null_drop ( wayland_null_client& client );

	wayland_null_surface* wayland_null_surface_of ( wayland_null_client& client, uint32_t id, wayland_kind kind );

	wayland_null_client* wayland_null_owner ( wayland_null_server& server, uint32_t surface );

	bool wayland_null_push ( const wayland_null_order& order );

	bool wayland_null_settle ( );

}

#endif