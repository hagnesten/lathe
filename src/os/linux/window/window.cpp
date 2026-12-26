#include "os/linux/window/window.h"
#include "os/linux/x11/x11.h"
#include "os/linux/x11_selection/x11_selection.h"
#include "os/linux/x11_randr/x11_randr.h"
#include "os/linux/x11_drop/x11_drop.h"
#include "os/linux/x11_raw/x11_raw.h"
#include "os/linux/wayland_relative/wayland_relative.h"
#include "os/linux/wayland_scale/wayland_scale.h"
#include "os/linux/wayland_icon/wayland_icon.h"
#include "os/window/keys/keys.h"
#include "os/window/keysyms/keysyms.h"
#include "os/window/compose_file/compose_file.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/utf/utf.h"

#if defined ( __linux__ )

bool os::linux_frame_put ( x11_link& link, linux_frame& frame, const uint32_t* pixels, int32_t width, int32_t height ) {

	if ( !pixels || width <= 0 || height <= 0 || link.shm_major == 0 || link.shm_broken )
		return false;

	int64_t size = static_cast < int64_t > ( width ) * height * 4;

	if ( width != frame.width || height != frame.height ) {

		linux_frame_drop ( link, frame );

		for ( x11_shared& buffer : frame.buffers ) {

			if ( !x11_shm_make ( link, buffer, size ) ) {

				linux_frame_drop ( link, frame );

				return false;

			}

		}

		frame.width = width;
		frame.height = height;

	}

	x11_shared& buffer = frame.buffers [ frame.turn ];

	x11_shm_wait ( link, buffer, X11_SHM_WAIT );
	stock::bytes_copy ( buffer.bytes, pixels, size );
	frame.turn = ( frame.turn + 1 ) % LINUX_FRAME_BUFFERS;

	return x11_shm_put ( link, frame.target, buffer, width, height, true );

}

void os::linux_frame_drop ( x11_link& link, linux_frame& frame ) {

	for ( x11_shared& buffer : frame.buffers )
		x11_shm_drop ( link, buffer );

	frame.width = 0;
	frame.height = 0;
	frame.turn = 0;

}

void os::linux_frame_done ( uint32_t drawable, uint32_t segment ) {

	window* on = window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( drawable ) ) );

	if ( !on || !on->presenter )
		return;

	for ( x11_shared& buffer : static_cast < linux_frame* > ( on->presenter )->buffers )
		if ( buffer.segment == segment )
			buffer.busy = false;

}

void os::linux_frame_release ( window* on ) {

	if ( !on || !on->presenter )
		return;

	linux_frame* frame = static_cast < linux_frame* > ( on->presenter );

	if ( linux_windows_now.link )
		linux_frame_drop ( *linux_windows_now.link, *frame );

	stock::destruct ( frame );
	stock::release ( frame );
	on->presenter = nullptr;

}

uint32_t os::linux_window_id ( const window* of ) {

	return static_cast < uint32_t > ( reinterpret_cast < uintptr_t > ( of->handle ) );

}

void os::linux_window_hints ( x11_link& link, window* on, int32_t x, int32_t y, int32_t width, int32_t height, bool focus ) {

	uint32_t sizes [ 18 ] = { };
	uint32_t hints [ 9 ] = { };
	uint32_t never = 0;

	sizes [ 0 ] = 0x1u | 0x2u | 0x4u | 0x8u | ( on->resizable ? 0u : 0x10u | 0x20u );
	sizes [ 1 ] = static_cast < uint32_t > ( x );
	sizes [ 2 ] = static_cast < uint32_t > ( y );
	sizes [ 3 ] = static_cast < uint32_t > ( width );
	sizes [ 4 ] = static_cast < uint32_t > ( height );
	sizes [ 5 ] = static_cast < uint32_t > ( width );
	sizes [ 6 ] = static_cast < uint32_t > ( height );
	sizes [ 7 ] = static_cast < uint32_t > ( width );
	sizes [ 8 ] = static_cast < uint32_t > ( height );
	hints [ 0 ] = 0x1u | 0x2u;
	hints [ 1 ] = focus ? 1u : 0u;
	hints [ 2 ] = 1u;
	x11_change_property ( link, linux_window_id ( on ), X11_ATOM_WM_NORMAL_HINTS, X11_ATOM_WM_SIZE_HINTS, 32, sizes, 18 );
	x11_change_property ( link, linux_window_id ( on ), X11_ATOM_WM_HINTS, X11_ATOM_WM_HINTS, 32, hints, 9 );

	if ( !focus )
		x11_change_property ( link, linux_window_id ( on ), link.net_user_time, X11_ATOM_CARDINAL, 32, &never, 1 );

}

void os::linux_window_key ( x11_link& link, window* on, const uint8_t* event, bool show, bool type ) {

	uint8_t code = event [ 0 ] & 0x7Fu;
	key which = key_from_evdev ( event [ 1 ] >= 8 ? event [ 1 ] - 8u : 0u );
	uint32_t state = x11_read16 ( event + 28 );
	uint32_t keysym = type && code == X11_KEY_PRESS ? x11_keysym ( link, event [ 1 ], state ) : 0u;

	if ( show && which != key::NONE )
		window_note_key ( on, which, code == X11_KEY_PRESS, key_code ( which ) );

	if ( keysym != 0 )
		window_note_keysym ( on, keysym, ( state & ( KEYSYMS_CONTROL | KEYSYMS_ALT ) ) == 0 );

}

bool os::linux_window_hold ( window* on ) {

	const window_input& input = on->input;
	wayland_link* wayland = linux_windows_now.wayland;
	x11_link* link = linux_windows_now.link;
	int32_t x = input.mouse_inside ? stock::clamp ( input.mouse_x, 0, on->width - 1 ) : on->width / 2;
	int32_t y = input.mouse_inside ? stock::clamp ( input.mouse_y, 0, on->height - 1 ) : on->height / 2;

	if ( !wayland && !link )
		return false;

	if ( wayland ? wayland_relative_hold ( *wayland, on ) : x11_raw_hold ( *link, linux_window_id ( on ), x, y ) )
		return true;

	if ( linux_windows_now.hold_refused || ( wayland ? wayland_relative_known ( *wayland ) : x11_raw_start ( *link ) ) )
		return false;

	stock::text said = stock::writer ( ).add ( "The mouse cannot turn the view: " ).add ( wayland ? "the compositor offers no zwp_relative_pointer_manager_v1 or no zwp_pointer_constraints_v1" : "the X server has no XInput 2.1" ).letter ( '\n' ).take ( );

	linux_windows_now.hold_refused = true;
	console_write ( said.get ( ), said.size ( ) );

	return false;

}

void os::linux_window_free ( ) {

	if ( linux_windows_now.wayland )
		wayland_relative_free ( *linux_windows_now.wayland );
	else if ( linux_windows_now.link )
		x11_raw_free ( *linux_windows_now.link );

}

void os::linux_window_event ( x11_link& link, const uint8_t* event ) {

	uint8_t code = event [ 0 ] & 0x7Fu;
	uint32_t id = 0;

	if ( code == X11_MAPPING_NOTIFY ) {

		if ( event [ 4 ] == X11_MAPPING_KEYBOARD )
			x11_keymap ( link );

		return;

	}

	if ( code == X11_GENERIC_EVENT ) {

		event_moment heard ( event_time ( events_now.clock, x11_read32 ( event + 12 ), clock_now ( ) ) );
		double travel [ 2 ] = { };

		stock::bytes_copy ( travel, event + 16, sizeof ( travel ) );

		for ( window* each : windows_now.system->open )
			if ( each->input.capture_applied )
				window_note_drift ( each, travel [ 0 ], travel [ 1 ] );

		return;

	}

	if ( code == X11_SELECTION_REQUEST ) {

		linux_clipboard_answer ( link, event );

		return;

	}

	if ( code == X11_SELECTION_CLEAR ) {

		linux_clipboard_lost ( link, event );

		return;

	}

	if ( code == X11_PROPERTY_NOTIFY && x11_selection_step ( link, event ) )
		return;

	if ( code == X11_PROPERTY_NOTIFY && x11_read32 ( event + 4 ) == link.screen.root ) {

		uint32_t atom = x11_read32 ( event + 8 );

		if ( atom != 0 && ( atom == link.net_workarea || atom == link.net_desktop ) ) {

			linux_windows_now.monitors_known = false;
			linux_windows_now.monitors_changed = true;

		}

		return;

	}

	if ( link.shm_event != 0 && code == link.shm_event ) {

		linux_frame_done ( x11_read32 ( event + 4 ), x11_read32 ( event + 12 ) );

		return;

	}

	if ( code == X11_CLIENT_MESSAGE && x11_drop_event ( link, event ) )
		return;

	if ( code == X11_CLIENT_MESSAGE && linux_windows_now.xim && x11_xim_event ( link, *linux_windows_now.xim, event ) )
		return;

	if ( x11_fixes_event ( link, event ) ) {

		window* owner = window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( x11_read32 ( event + 4 ) ) ) );

		if ( owner && owner->clipboard_watched && x11_read32 ( event + 12 ) == link.clipboard )
			event_push ( event_make ( owner, event_kind::CLIPBOARD_CHANGED ) );

		return;

	}

	if ( x11_randr_event ( link, event ) ) {

		linux_windows_now.monitors_known = false;
		linux_windows_now.monitors_changed = true;

		return;

	}

	if ( code >= X11_KEY_PRESS && code <= X11_LEAVE_NOTIFY )
		id = x11_read32 ( event + 12 );
	else if ( code == X11_CONFIGURE_NOTIFY || code == X11_MAP_NOTIFY || code == X11_UNMAP_NOTIFY )
		id = x11_read32 ( event + 8 );
	else
		id = x11_read32 ( event + 4 );

	window* on = window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( id ) ) );

	if ( !on )
		return;

	int32_t x = static_cast < int16_t > ( x11_read16 ( event + 24 ) );
	int32_t y = static_cast < int16_t > ( x11_read16 ( event + 26 ) );
	event_moment heard ( code >= X11_KEY_PRESS && code <= X11_MOTION_NOTIFY ? event_time ( events_now.clock, x11_read32 ( event + 4 ), clock_now ( ) ) : 0 );

	if ( code == X11_KEY_PRESS || code == X11_KEY_RELEASE ) {

		bool show = true;
		bool sent = linux_windows_now.xim && x11_xim_key ( link, *linux_windows_now.xim, on, event, show );

		linux_window_key ( link, on, event, show, !sent );

	} else if ( code == X11_BUTTON_PRESS || code == X11_BUTTON_RELEASE ) {

		uint8_t button = event [ 1 ];
		bool down = code == X11_BUTTON_PRESS;

		if ( button >= 4 && button <= 7 ) {

			if ( down )
				window_note_wheel ( on, button == 6 ? -1.0f : button == 7 ? 1.0f : 0.0f, button == 4 ? 1.0f : button == 5 ? -1.0f : 0.0f, x, y );

		} else if ( button >= 1 && button <= 9 ) {

			const mouse_button buttons [ 10 ] = { mouse_button::LEFT, mouse_button::LEFT, mouse_button::MIDDLE, mouse_button::RIGHT, mouse_button::LEFT, mouse_button::LEFT, mouse_button::LEFT, mouse_button::LEFT, mouse_button::BACK, mouse_button::FORWARD };

			window_note_button ( on, buttons [ button ], down, x, y );

		}

	} else if ( code == X11_MOTION_NOTIFY || code == X11_ENTER_NOTIFY ) {

		window_note_mouse_move ( on, x, y );

	} else if ( code == X11_LEAVE_NOTIFY ) {

		window_note_mouse_left ( on );

	} else if ( code == X11_FOCUS_IN || code == X11_FOCUS_OUT ) {

		window_note_focus ( on, code == X11_FOCUS_IN );

		if ( linux_windows_now.xim )
			x11_xim_focus ( link, *linux_windows_now.xim, id, code == X11_FOCUS_IN );

	} else if ( code == X11_CONFIGURE_NOTIFY ) {

		int32_t width = x11_read16 ( event + 20 );
		int32_t height = x11_read16 ( event + 22 );
		int32_t x = static_cast < int16_t > ( x11_read16 ( event + 16 ) );
		int32_t y = static_cast < int16_t > ( x11_read16 ( event + 18 ) );
		int64_t now = clock_now ( );

		if ( now < on->size_until && ( width != on->asked_width || height != on->asked_height ) ) {

			on->held_width = width;
			on->held_height = height;
			on->size_held = true;

		} else {

			on->size_until = 0;
			on->size_held = false;
			window_note_size ( on, on->minimized ? WINDOW_SIZE_MINIMIZED : on->maximized ? WINDOW_SIZE_MAXIMIZED : WINDOW_SIZE_RESTORED, width, height );

		}

		if ( ( event [ 0 ] & 0x80u ) && now < on->place_until && ( x != on->asked_x || y != on->asked_y ) ) {

			on->held_x = x;
			on->held_y = y;
			on->place_held = true;

		} else if ( event [ 0 ] & 0x80u ) {

			on->place_until = 0;
			on->place_held = false;
			window_note_move ( on, x, y );

		}

	} else if ( code == X11_MAP_NOTIFY || code == X11_UNMAP_NOTIFY ) {

		on->visible = code == X11_MAP_NOTIFY;

	} else if ( code == X11_CLIENT_MESSAGE ) {

		if ( x11_read32 ( event + 8 ) == link.protocols && x11_read32 ( event + 12 ) == link.delete_window )
			event_push ( event_make ( on, event_kind::CLOSE_REQUESTED ) );

	}

}

#endif