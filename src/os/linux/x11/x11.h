#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"

#if defined ( __linux__ )

#define X11_CREATE_WINDOW 1
#define X11_CHANGE_ATTRIBUTES 2
#define X11_DESTROY_WINDOW 4
#define X11_MAP_WINDOW 8
#define X11_UNMAP_WINDOW 10
#define X11_CONFIGURE_WINDOW 12
#define X11_GET_GEOMETRY 14
#define X11_QUERY_TREE 15
#define X11_INTERN_ATOM 16
#define X11_GET_ATOM_NAME 17
#define X11_CHANGE_PROPERTY 18
#define X11_DELETE_PROPERTY 19
#define X11_GET_PROPERTY 20
#define X11_SET_SELECTION_OWNER 22
#define X11_GET_SELECTION_OWNER 23
#define X11_CONVERT_SELECTION 24
#define X11_SEND_EVENT 25
#define X11_GRAB_POINTER 26
#define X11_UNGRAB_POINTER 27
#define X11_TRANSLATE_COORDINATES 40
#define X11_OPEN_FONT 45
#define X11_CLOSE_FONT 46
#define X11_CREATE_GC 55
#define X11_FREE_GC 60
#define X11_CREATE_PIXMAP 53
#define X11_FREE_PIXMAP 54
#define X11_FILL_RECTANGLES 70
#define X11_PUT_IMAGE 72
#define X11_GET_IMAGE 73
#define X11_QUERY_EXTENSION 98
#define X11_CREATE_CURSOR 93
#define X11_CREATE_GLYPH_CURSOR 94
#define X11_FREE_CURSOR 95
#define X11_GET_INPUT_FOCUS 43
#define X11_GET_KEYBOARD_MAPPING 101

#define X11_ERROR 0
#define X11_REPLY 1
#define X11_KEY_PRESS 2
#define X11_KEY_RELEASE 3
#define X11_BUTTON_PRESS 4
#define X11_BUTTON_RELEASE 5
#define X11_MOTION_NOTIFY 6
#define X11_ENTER_NOTIFY 7
#define X11_LEAVE_NOTIFY 8
#define X11_FOCUS_IN 9
#define X11_FOCUS_OUT 10
#define X11_EXPOSE 12
#define X11_MAP_NOTIFY 19
#define X11_UNMAP_NOTIFY 18
#define X11_CONFIGURE_NOTIFY 22
#define X11_PROPERTY_NOTIFY 28
#define X11_SELECTION_CLEAR 29
#define X11_SELECTION_REQUEST 30
#define X11_SELECTION_NOTIFY 31
#define X11_CLIENT_MESSAGE 33
#define X11_MAPPING_NOTIFY 34
#define X11_GENERIC_EVENT 35
#define X11_MAPPING_KEYBOARD 1

#define X11_EVENT_KEY_PRESS 0x1u
#define X11_EVENT_KEY_RELEASE 0x2u
#define X11_EVENT_BUTTON_PRESS 0x4u
#define X11_EVENT_BUTTON_RELEASE 0x8u
#define X11_EVENT_ENTER 0x10u
#define X11_EVENT_LEAVE 0x20u
#define X11_EVENT_POINTER_MOTION 0x40u
#define X11_EVENT_EXPOSURE 0x8000u
#define X11_EVENT_STRUCTURE 0x20000u
#define X11_EVENT_FOCUS 0x200000u
#define X11_EVENT_PROPERTY 0x400000u

#define X11_WINDOW_BACK_PIXEL 0x2u
#define X11_WINDOW_BIT_GRAVITY 0x10u
#define X11_WINDOW_EVENT_MASK 0x800u
#define X11_WINDOW_CURSOR 0x4000u

#define X11_CONFIGURE_X 0x1u
#define X11_CONFIGURE_Y 0x2u
#define X11_CONFIGURE_WIDTH 0x4u
#define X11_CONFIGURE_HEIGHT 0x8u

#define X11_ATOM_PRIMARY 1u
#define X11_ATOM_ATOM 4u
#define X11_ATOM_CARDINAL 6u
#define X11_ATOM_STRING 31u
#define X11_ATOM_WM_HINTS 35u
#define X11_ATOM_WM_NAME 39u
#define X11_ATOM_WM_NORMAL_HINTS 40u
#define X11_ATOM_WM_SIZE_HINTS 41u
#define X11_ATOM_RESOURCE_MANAGER 23u

#define X11_STATE_SHIFT 0x1u
#define X11_STATE_LOCK 0x2u
#define X11_STATE_CONTROL 0x4u
#define X11_STATE_MOD2 0x10u

#define X11_SHM_QUERY_VERSION 0
#define X11_SHM_ATTACH 1
#define X11_SHM_DETACH 2
#define X11_SHM_PUT_IMAGE 3
#define X11_SHM_NAME "MIT-SHM"
#define X11_SHM_OFF "LATHE_X11_NO_SHM"
#define X11_SHM_WAIT 250000000ll
#define X11_Z_PIXMAP 2

#define X11_SETUP_ROOM 1048576
#define X11_READ_ROOM 65536
#define X11_EVENT_SIZE 32
#define X11_CURSOR_GLYPHS 13
#define X11_PROPERTY_HEAD 24
#define X11_SELECTION_WAIT 2000000000ll

namespace os {

	struct x11_screen {

		uint32_t root = 0;
		uint32_t visual = 0;
		uint32_t white = 0;
		uint32_t black = 0;
		uint8_t depth = 24;
		uint16_t width = 0;
		uint16_t height = 0;
		uint16_t width_mm = 0;
		uint16_t height_mm = 0;

	};

	struct x11_shared {

		uint32_t segment = 0;
		int32_t id = -1;
		uint8_t* bytes = nullptr;
		int64_t size = 0;
		bool busy = false;

	};

	struct x11_transfer {

		uint32_t requestor = 0;
		uint32_t property = 0;
		uint32_t kind = 0;
		int64_t at = 0;
		int64_t until = 0;
		stock::list < char > words;

	};

	struct x11_axis {

		uint32_t source = 0;
		int32_t number = 0;
		double least = 0.0;
		double most = 0.0;
		double last = 0.0;
		bool known = false;

	};

	struct x11_raw {

		uint8_t major = 0;
		bool probed = false;
		uint32_t blank = 0;
		uint32_t spot = 0;
		stock::list < x11_axis > axes;

	};

	struct x11_link {

		int32_t socket = -1;
		uint32_t id_base = 0;
		uint32_t id_mask = 0;
		uint32_t sequence = 0;
		uint32_t awaiting = 0;
		int64_t request_most = 0;
		uint8_t image_bits = 32;
		bool broken = false;
		x11_screen screen;
		stock::list < uint8_t > out;
		stock::list < uint8_t > in;
		stock::list < uint8_t > events;
		int32_t in_at = 0;
		int32_t events_at = 0;
		uint32_t protocols = 0;
		uint32_t delete_window = 0;
		uint32_t net_name = 0;
		uint32_t utf8 = 0;
		uint32_t net_state = 0;
		uint32_t net_fullscreen = 0;
		uint32_t net_hidden = 0;
		uint32_t net_maximized_horizontal = 0;
		uint32_t net_maximized_vertical = 0;
		uint32_t net_user_time = 0;
		uint32_t change_state = 0;
		uint32_t clipboard = 0;
		uint32_t targets = 0;
		uint32_t text = 0;
		uint32_t incremental = 0;
		uint32_t pasted = 0;
		int64_t patience = X11_SELECTION_WAIT;
		uint32_t plain = 0;
		uint32_t plain_utf8 = 0;
		stock::list < x11_transfer > transfers;
		uint32_t gc = 0;
		uint32_t cursor_font = 0;
		uint32_t cursors [ X11_CURSOR_GLYPHS ] = { };
		uint8_t min_keycode = 8;
		uint8_t max_keycode = 255;
		int32_t keysyms_per = 0;
		stock::list < uint32_t > keysyms;
		uint8_t shm_major = 0;
		uint8_t shm_event = 0;
		bool shm_broken = false;
		uint32_t error_sequence = 0;
		uint8_t error_code = 0;
		bool error_seen = false;
		uint8_t randr_major = 0;
		uint8_t randr_event = 0;
		uint32_t randr_minor = 0;
		bool randr_probed = false;
		uint8_t fixes_major = 0;
		uint8_t fixes_event = 0;
		bool fixes_probed = false;
		x11_raw raw;
		uint32_t net_workarea = 0;
		uint32_t net_desktop = 0;
		uint32_t xdnd_aware = 0;
		uint32_t xdnd_enter = 0;
		uint32_t xdnd_position = 0;
		uint32_t xdnd_status = 0;
		uint32_t xdnd_leave = 0;
		uint32_t xdnd_drop = 0;
		uint32_t xdnd_finished = 0;
		uint32_t xdnd_selection = 0;
		uint32_t xdnd_types = 0;
		uint32_t xdnd_copy = 0;
		uint32_t uri_list = 0;
		uint32_t drag_source = 0;
		uint32_t drag_target = 0;
		uint32_t drag_version = 0;
		bool drag_files = false;
		int32_t drag_x = 0;
		int32_t drag_y = 0;

	};

	extern uint32_t x11_ids_made;

	bool x11_display ( stock::text& path, stock::text& number );

	bool x11_available ( );

	bool x11_connect ( x11_link& link, stock::text& why );

	void x11_disconnect ( x11_link& link );

	bool x11_authority ( const stock::text& number, stock::text& name, stock::list < uint8_t >& data );

	uint32_t x11_new_id ( x11_link& link );

	void x11_put8 ( stock::list < uint8_t >& out, uint32_t value );

	void x11_put16 ( stock::list < uint8_t >& out, uint32_t value );

	void x11_put32 ( stock::list < uint8_t >& out, uint32_t value );

	void x11_put_bytes ( stock::list < uint8_t >& out, const void* data, int32_t size );

	uint32_t x11_begin ( x11_link& link, uint8_t opcode, uint8_t data, int32_t words );

	bool x11_flush ( x11_link& link );

	bool x11_read ( x11_link& link, int64_t nanoseconds );

	void x11_sort ( x11_link& link );

	bool x11_reply ( x11_link& link, uint32_t sequence, stock::list < uint8_t >& reply );

	bool x11_reply_wait ( x11_link& link, uint32_t sequence, stock::list < uint8_t >& reply );

	bool x11_next_event ( x11_link& link, uint8_t* event );

	uint16_t x11_read16 ( const uint8_t* at );

	uint32_t x11_read32 ( const uint8_t* at );

	uint32_t x11_atom ( x11_link& link, const char* name );

	void x11_change_property ( x11_link& link, uint32_t window, uint32_t property, uint32_t type, uint8_t format, const void* data, int32_t count );

	bool x11_get_property ( x11_link& link, uint32_t window, uint32_t property, uint32_t type, stock::list < uint8_t >& value );

	void x11_configure ( x11_link& link, uint32_t window, uint32_t mask, const int32_t* values, int32_t count );

	bool x11_put_image ( x11_link& link, uint32_t window, const uint32_t* pixels, int32_t width, int32_t height );

	bool x11_get_image ( x11_link& link, uint32_t drawable, int32_t width, int32_t height, stock::list < uint32_t >& out );

	void x11_note_error ( x11_link& link, const uint8_t* packet );

	bool x11_failed ( const x11_link& link, uint32_t sequence );

	bool x11_shm_start ( x11_link& link );

	bool x11_shm_make ( x11_link& link, x11_shared& out, int64_t size );

	void x11_shm_drop ( x11_link& link, x11_shared& buffer );

	bool x11_shm_probe ( x11_link& link, x11_shared& buffer );

	bool x11_shm_put ( x11_link& link, uint32_t drawable, x11_shared& buffer, int32_t width, int32_t height, bool notify );

	bool x11_shm_wait ( x11_link& link, x11_shared& buffer, int64_t nanoseconds );

	void x11_send_state ( x11_link& link, uint32_t window, bool add, uint32_t first, uint32_t second );

	uint32_t x11_cursor ( x11_link& link, int32_t which );

	int32_t x11_dpi ( x11_link& link );

	bool x11_take_event ( x11_link& link, uint8_t code, uint32_t window, uint8_t* event, int64_t nanoseconds );

	void x11_send_event ( x11_link& link, uint32_t window, const uint8_t* event );

	bool x11_keymap ( x11_link& link );

	uint32_t x11_keysym ( const x11_link& link, uint8_t keycode, uint32_t state );

}

#endif