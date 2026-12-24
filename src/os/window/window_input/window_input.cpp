#include "os/window/window_input/window_input.h"
#include "os/window/window/window.h"
#include "os/windows/window/window.h"
#include "os/linux/window/window.h"
#include "os/windows/pointers/pointers.h"
#include "os/linux/wayland_text/wayland_text.h"
#include "os/linux/x11_xim/x11_xim.h"
#include "os/window/keysyms/keysyms.h"
#include "os/window/compose_file/compose_file.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/utf/utf.h"
#include "stock/containers/list/list.h"

constinit os::window_ime_source os::window_ime_now;

bool os::key_down ( const window* on, key which ) {

	if ( !on || which <= key::NONE || which >= key::COUNT )
		return false;

	return on->input.keys [ static_cast < int32_t > ( which ) ];

}

void os::window_hold_key ( window* on, key which, bool down ) {

	if ( on && which > key::NONE && which < key::COUNT )
		on->input.keys [ static_cast < int32_t > ( which ) ] = down;

}

uint32_t os::key_modifiers ( const window* on ) {

	return on ? window_modifiers_now ( on ) : 0u;

}

bool os::mouse_down ( const window* on, mouse_button which ) {

	if ( !on || which < mouse_button::LEFT || which >= mouse_button::COUNT )
		return false;

	return ( on->input.buttons & ( 1u << static_cast < uint32_t > ( which ) ) ) != 0;

}

void os::window_hold_button ( window* on, mouse_button which, bool down ) {

	if ( !on || which < mouse_button::LEFT || which >= mouse_button::COUNT )
		return;

	uint32_t bit = 1u << static_cast < uint32_t > ( which );

	on->input.buttons = down ? on->input.buttons | bit : on->input.buttons & ~bit;

}

void os::window_capture_mouse ( window* on, bool capture ) {

	if ( !on || on->input.capture_wanted == capture )
		return;

	on->input.capture_wanted = capture;
	window_register_raw ( on, capture );
	window_apply_capture ( on );

}

void os::window_note_key ( window* on, key which, bool down, uint32_t code ) {

	bool* held = on->input.keys + static_cast < int32_t > ( which );
	bool was = *held;

	if ( !down && !was ) {

		if ( which != key::PRINT_SCREEN )
			return;

		window_note_key ( on, which, true, code );

	}

	*held = down;

	event made = event_make ( on, down ? event_kind::KEY_DOWN : event_kind::KEY_UP );

	made.pressed = which;
	made.repeat = down && was;
	made.code = code;
	made.modifiers = window_modifiers_now ( on );
	event_push ( made );

}

void os::window_note_unit ( window* on, uint32_t unit ) {

	uint32_t pending = on->input.high_surrogate;

	if ( unit >= 0xD800u && unit <= 0xDBFFu ) {

		if ( pending )
			window_note_code_point ( on, UTF_REPLACEMENT );

		on->input.high_surrogate = unit;

		return;

	}

	on->input.high_surrogate = 0;

	if ( unit >= 0xDC00u && unit <= 0xDFFFu ) {

		window_note_code_point ( on, pending ? 0x10000u + ( ( pending - 0xD800u ) << 10 ) + ( unit - 0xDC00u ) : UTF_REPLACEMENT );

		return;

	}

	if ( pending )
		window_note_code_point ( on, UTF_REPLACEMENT );

	window_note_code_point ( on, unit );

}

void os::window_note_code_point ( window* on, uint32_t code ) {

	if ( code < 0x20u || code == 0x7Fu || ( code >= 0x80u && code <= 0x9Fu ) || code > 0x10FFFFu || ( code >= 0xD800u && code <= 0xDFFFu ) )
		return;

	event made = event_make ( on, event_kind::TEXT );
	char letters [ 4 ] = { };
	int32_t size = stock::utf8_write ( code, letters );

	made.code = code;
	made.modifiers = window_modifiers_now ( on );
	event_keep ( made, letters, size );
	event_push ( made );

}

void os::window_note_keysym ( window* on, uint32_t keysym, bool typing ) {

	stock::list < uint32_t > made;

	if ( !typing ) {

		compose_reset ( on->input.compose );

		return;

	}

	int32_t count = compose_type ( compose_files ( ), on->input.compose, keysym, made );

	if ( count == COMPOSE_PASS ) {

		uint32_t letter = keysym_letter ( keysym );

		if ( letter != 0 )
			window_note_code_point ( on, letter );

		return;

	}

	for ( uint32_t code : made )
		window_note_code_point ( on, code );

}

void os::window_note_mouse_left ( window* on ) {

	if ( !on->input.mouse_inside )
		return;

	on->input.mouse_inside = false;

	event made = event_make ( on, event_kind::MOUSE_LEFT );

	made.x = on->input.mouse_x;
	made.y = on->input.mouse_y;
	event_push ( made );

}

void os::window_note_wheel ( window* on, float steps_x, float steps_y, int32_t x, int32_t y ) {

	on->input.wheel_x += steps_x;
	on->input.wheel_y += steps_y;

	event made = event_make ( on, event_kind::MOUSE_WHEEL );

	made.delta_x = steps_x;
	made.delta_y = steps_y;
	made.x = x;
	made.y = y;
	made.modifiers = window_modifiers_now ( on );
	event_push ( made );

}

void os::window_note_motion ( window* on, int32_t delta_x, int32_t delta_y ) {

	if ( delta_x == 0 && delta_y == 0 )
		return;

	on->input.motion_x += delta_x;
	on->input.motion_y += delta_y;

	event made = event_make ( on, event_kind::MOUSE_MOTION );

	made.delta_x = static_cast < float > ( delta_x );
	made.delta_y = static_cast < float > ( delta_y );
	event_push ( made );

}

void os::window_note_drift ( window* on, double x, double y ) {

	on->input.drift_x = stock::clamp ( on->input.drift_x + x, -WINDOW_DRIFT_MOST, WINDOW_DRIFT_MOST );
	on->input.drift_y = stock::clamp ( on->input.drift_y + y, -WINDOW_DRIFT_MOST, WINDOW_DRIFT_MOST );

	int32_t whole_x = static_cast < int32_t > ( on->input.drift_x );
	int32_t whole_y = static_cast < int32_t > ( on->input.drift_y );

	on->input.drift_x -= whole_x;
	on->input.drift_y -= whole_y;
	window_note_motion ( on, whole_x, whole_y );

}

void os::window_note_paths ( window* on, int32_t x, int32_t y, const stock::list < stock::text >& paths ) {

	if ( !on || paths.empty ( ) )
		return;

	event made = event_make ( on, event_kind::FILES_DROPPED );

	made.x = x;
	made.y = y;

	for ( const stock::text& one : paths )
		event_keep ( made, one.get ( ), one.size ( ) );

	if ( made.count > 0 )
		event_push ( made );

}

void os::window_release_input ( window* on ) {

	for ( int32_t i = 1; i < static_cast < int32_t > ( key::COUNT ); i++ )
		if ( on->input.keys [ i ] )
			window_note_key ( on, static_cast < key > ( i ), false, key_code ( static_cast < key > ( i ) ) );

	for ( int32_t i = 0; i < static_cast < int32_t > ( mouse_button::COUNT ); i++ )
		if ( on->input.buttons & ( 1u << i ) )
			window_note_button ( on, static_cast < mouse_button > ( i ), false, on->input.mouse_x, on->input.mouse_y );

	window_cancel_contacts ( on );
	on->input.high_surrogate = 0;
	compose_reset ( on->input.compose );

}

#if defined ( _WIN32 )

uint32_t os::window_modifiers_now ( const window* on ) {

	const bool* keys = on->input.keys;
	uint32_t made = 0;

	if ( keys [ static_cast < int32_t > ( key::SHIFT_LEFT ) ] || keys [ static_cast < int32_t > ( key::SHIFT_RIGHT ) ] )
		made |= WINDOW_MODIFIER_SHIFT;

	if ( keys [ static_cast < int32_t > ( key::CONTROL_LEFT ) ] || keys [ static_cast < int32_t > ( key::CONTROL_RIGHT ) ] )
		made |= WINDOW_MODIFIER_CONTROL;

	if ( keys [ static_cast < int32_t > ( key::ALT_LEFT ) ] || keys [ static_cast < int32_t > ( key::ALT_RIGHT ) ] )
		made |= WINDOW_MODIFIER_ALT;

	if ( keys [ static_cast < int32_t > ( key::META_LEFT ) ] || keys [ static_cast < int32_t > ( key::META_RIGHT ) ] )
		made |= WINDOW_MODIFIER_META;

	if ( GetKeyState ( WIN32_VK_CAPITAL ) & 1 )
		made |= WINDOW_MODIFIER_CAPS_LOCK;

	if ( GetKeyState ( WIN32_VK_NUMLOCK ) & 1 )
		made |= WINDOW_MODIFIER_NUM_LOCK;

	return made;

}

void os::window_text_input ( window* on, bool enabled ) {

	if ( !on )
		return;

	on->input.text_enabled = enabled;
	ImmAssociateContextEx ( on->handle, nullptr, enabled ? WIN32_IACE_DEFAULT : 0u );

}

void os::window_text_area ( window* on, int32_t x, int32_t y, int32_t width, int32_t height ) {

	if ( !on )
		return;

	void* context = ImmGetContext ( on->handle );

	if ( !context )
		return;

	win32_composition_form composition = { };
	win32_candidate_form candidate = { };

	composition.style = WIN32_CFS_FORCE_POSITION;
	composition.current.x = x;
	composition.current.y = y;
	ImmSetCompositionWindow ( context, &composition );
	candidate.index = 0;
	candidate.style = WIN32_CFS_EXCLUDE;
	candidate.current.x = x;
	candidate.current.y = y + height;
	candidate.area.left = x;
	candidate.area.top = y;
	candidate.area.right = x + width;
	candidate.area.bottom = y + height;
	ImmSetCandidateWindow ( context, &candidate );
	ImmReleaseContext ( on->handle, context );

}

bool os::window_alt_graph_follows ( window* on, uint32_t message ) {

	win32_message next = { };
	uint32_t wanted_down = message == WIN32_WM_KEYDOWN || message == WIN32_WM_SYSKEYDOWN;

	if ( !PeekMessageW ( &next, on->handle, 0, 0, WIN32_PM_NOREMOVE ) )
		return false;

	bool next_down = next.message == WIN32_WM_KEYDOWN || next.message == WIN32_WM_SYSKEYDOWN;
	bool next_up = next.message == WIN32_WM_KEYUP || next.message == WIN32_WM_SYSKEYUP;

	if ( !( wanted_down ? next_down : next_up ) )
		return false;

	return ( next.wparam & 0xFFu ) == WIN32_VK_MENU && ( ( static_cast < uintptr_t > ( next.lparam ) >> 24 ) & 1u ) && next.time == static_cast < uint32_t > ( GetMessageTime ( ) );

}

bool os::window_input_message ( window* on, uint32_t message, uintptr_t wparam, intptr_t lparam, intptr_t& result ) {

	int32_t low = static_cast < int16_t > ( static_cast < uint16_t > ( static_cast < uintptr_t > ( lparam ) & 0xFFFFu ) );
	int32_t high = static_cast < int16_t > ( static_cast < uint16_t > ( ( static_cast < uintptr_t > ( lparam ) >> 16 ) & 0xFFFFu ) );

	result = 0;

	switch ( message ) {

		case WIN32_WM_KEYDOWN:
		case WIN32_WM_SYSKEYDOWN:
		case WIN32_WM_KEYUP:
		case WIN32_WM_SYSKEYUP: {

			bool down = message == WIN32_WM_KEYDOWN || message == WIN32_WM_SYSKEYDOWN;
			bool system = message == WIN32_WM_SYSKEYDOWN || message == WIN32_WM_SYSKEYUP;
			uint32_t virtual_key = static_cast < uint32_t > ( wparam & 0xFFu );
			uint32_t code = static_cast < uint32_t > ( ( static_cast < uintptr_t > ( lparam ) >> 16 ) & 0xFFu ) | ( ( ( static_cast < uintptr_t > ( lparam ) >> 24 ) & 1u ) ? KEYS_EXTENDED : 0u );

			if ( virtual_key == WIN32_VK_PROCESSKEY )
				return false;

			if ( ( code & 0xFFu ) == 0 ) {

				uint32_t mapped = MapVirtualKeyExW ( virtual_key, WIN32_MAPVK_VK_TO_VSC_EX, GetKeyboardLayout ( 0 ) );

				code = ( mapped & 0xFFu ) | ( ( mapped & 0xFF00u ) == 0xE000u ? KEYS_EXTENDED : 0u );

			}

			if ( virtual_key == WIN32_VK_CONTROL && !( code & KEYS_EXTENDED ) && window_alt_graph_follows ( on, message ) )
				return !system;

			key which = key_from_code ( code );

			if ( which != key::NONE ) {

				event_moment heard ( listening_time ( windows_now.system->heard, heard_kind::KEY, code, down, clock_now ( ) ) );

				window_note_key ( on, which, down, code );

			}

			return !system;

		}

		case WIN32_WM_CHAR:

			window_note_unit ( on, static_cast < uint32_t > ( wparam & 0xFFFFu ) );

			return true;

		case WIN32_WM_SYSCHAR:

			return wparam != ' ';

		case WIN32_WM_DEADCHAR:
		case WIN32_WM_SYSDEADCHAR:

			return true;

		case WIN32_WM_UNICHAR:

			if ( wparam == WIN32_UNICODE_NOCHAR ) {

				result = 1;

				return true;

			}

			window_note_code_point ( on, static_cast < uint32_t > ( wparam ) );

			return true;

		case WIN32_WM_IME_SETCONTEXT:

			result = DefWindowProcW ( on->handle, message, wparam, static_cast < intptr_t > ( static_cast < uintptr_t > ( lparam ) & ~static_cast < uintptr_t > ( WIN32_ISC_SHOW_COMPOSITION ) ) );

			return true;

		case WIN32_WM_IME_STARTCOMPOSITION:

			on->input.composing = true;
			event_push ( event_make ( on, event_kind::COMPOSITION_STARTED ) );

			return true;

		case WIN32_WM_IME_COMPOSITION:

			window_note_composition ( on, lparam );

			return true;

		case WIN32_WM_IME_ENDCOMPOSITION:

			if ( on->input.composing )
				event_push ( event_make ( on, event_kind::COMPOSITION_ENDED ) );

			on->input.composing = false;

			return true;

		case WIN32_WM_IME_CHAR:

			return true;

		case WIN32_WM_MOUSEMOVE:

			window_note_mouse_move ( on, low, high );

			return true;

		case WIN32_WM_MOUSELEAVE:

			window_note_mouse_left ( on );

			return true;

		case WIN32_WM_LBUTTONDOWN:
		case WIN32_WM_LBUTTONUP:

			window_heard_button ( on, mouse_button::LEFT, message == WIN32_WM_LBUTTONDOWN, low, high );

			return true;

		case WIN32_WM_RBUTTONDOWN:
		case WIN32_WM_RBUTTONUP:

			window_heard_button ( on, mouse_button::RIGHT, message == WIN32_WM_RBUTTONDOWN, low, high );

			return true;

		case WIN32_WM_MBUTTONDOWN:
		case WIN32_WM_MBUTTONUP:

			window_heard_button ( on, mouse_button::MIDDLE, message == WIN32_WM_MBUTTONDOWN, low, high );

			return true;

		case WIN32_WM_XBUTTONDOWN:
		case WIN32_WM_XBUTTONUP:

			window_heard_button ( on, ( ( wparam >> 16 ) & 0xFFFFu ) == 2 ? mouse_button::FORWARD : mouse_button::BACK, message == WIN32_WM_XBUTTONDOWN, low, high );
			result = 1;

			return true;

		case WIN32_WM_MOUSEWHEEL:
		case WIN32_WM_MOUSEHWHEEL: {

			float steps = static_cast < float > ( static_cast < int16_t > ( static_cast < uint16_t > ( ( wparam >> 16 ) & 0xFFFFu ) ) ) / static_cast < float > ( WIN32_WHEEL_DELTA );
			win32_point at = { low, high };

			ScreenToClient ( on->handle, &at );

			if ( message == WIN32_WM_MOUSEWHEEL )
				window_note_wheel ( on, 0.0f, steps, at.x, at.y );
			else
				window_note_wheel ( on, steps, 0.0f, at.x, at.y );

			return true;

		}

		case WIN32_WM_INPUT:

			if ( !windows_now.system->heard.window )
				window_note_raw ( on, lparam );

			return false;

		case WIN32_WM_DROPFILES:

			window_note_files ( on, reinterpret_cast < void* > ( wparam ) );

			return true;

		case WIN32_WM_SETCURSOR:

			if ( ( static_cast < uintptr_t > ( lparam ) & 0xFFFFu ) != WIN32_HTCLIENT )
				return false;

			window_apply_cursor ( on );
			result = 1;

			return true;

		case WIN32_WM_SYSCOMMAND:

			return ( wparam & 0xFFF0u ) == WIN32_SC_KEYMENU && lparam == 0;

		case WIN32_WM_POINTERUPDATE:
		case WIN32_WM_POINTERDOWN:
		case WIN32_WM_POINTERUP:
		case WIN32_WM_POINTERCAPTURECHANGED:

			return win32_pointer_message ( on, message, static_cast < uint32_t > ( wparam & 0xFFFFu ) );

		default:

			return false;

	}

}

int32_t os::window_ime_read_system ( void* context, uint32_t which, void* out, uint32_t size ) {

	return ImmGetCompositionStringW ( context, which, out, size );

}

int32_t os::window_ime_read_now ( void* context, uint32_t which, void* out, uint32_t size ) {

	return window_ime_now.read ? window_ime_now.read ( context, which, out, size ) : window_ime_read_system ( context, which, out, size );

}

stock::text os::window_composition_text ( void* context, uint32_t which ) {

	int32_t bytes = window_ime_read_now ( context, which, nullptr, 0 );

	if ( bytes <= 0 )
		return stock::text ( );

	stock::list < wchar_t > wide;

	wide.resize ( bytes / 2 + 1 );
	bytes = window_ime_read_now ( context, which, wide.data ( ), static_cast < uint32_t > ( bytes ) );

	return stock::narrow ( wide.data ( ), bytes > 0 ? bytes / 2 : 0 );

}

void os::window_note_composition ( window* on, intptr_t flags ) {

	void* context = ImmGetContext ( on->handle );

	if ( !context )
		return;

	uint32_t asked = static_cast < uint32_t > ( flags );

	if ( asked & WIN32_GCS_RESULTSTR ) {

		stock::text result = window_composition_text ( context, WIN32_GCS_RESULTSTR );
		event made = event_make ( on, event_kind::COMPOSITION_COMMITTED );

		event_keep ( made, result.get ( ), result.size ( ) );
		made.caret = stock::utf8_count ( result.get ( ), result.size ( ) );
		event_push ( made );

		for ( int32_t at = 0; at < result.size ( ); ) {

			uint32_t code = 0;

			at += stock::utf8_read ( result.get ( ) + at, result.size ( ) - at, code );
			window_note_code_point ( on, code );

		}

	}

	if ( asked & WIN32_GCS_COMPSTR ) {

		stock::text shown = window_composition_text ( context, WIN32_GCS_COMPSTR );
		event made = event_make ( on, event_kind::COMPOSITION_UPDATED );
		int32_t caret = stock::utf8_count ( shown.get ( ), shown.size ( ) );

		if ( asked & WIN32_GCS_CURSORPOS ) {

			int32_t units = window_ime_read_now ( context, WIN32_GCS_CURSORPOS, nullptr, 0 ) & 0xFFFF;
			stock::list < wchar_t > wide;

			stock::widen ( shown.get ( ), shown.size ( ), wide );
			units = units < wide.count ( ) ? units : wide.count ( );
			caret = stock::narrow ( wide.data ( ), units ).size ( );
			caret = stock::utf8_count ( shown.get ( ), caret );

		}

		event_keep ( made, shown.get ( ), shown.size ( ) );
		made.caret = caret;
		event_push ( made );

	}

	ImmReleaseContext ( on->handle, context );

}

void os::window_note_mouse_move ( window* on, int32_t x, int32_t y ) {

	bool moved = x != on->input.mouse_x || y != on->input.mouse_y;

	on->input.mouse_x = x;
	on->input.mouse_y = y;

	if ( !on->input.mouse_inside ) {

		win32_track_mouse track = { };

		track.size = sizeof ( win32_track_mouse );
		track.flags = WIN32_TME_LEAVE;
		track.window = on->handle;
		TrackMouseEvent ( &track );
		on->input.mouse_inside = true;

		event entered = event_make ( on, event_kind::MOUSE_ENTERED );

		entered.x = x;
		entered.y = y;
		event_push ( entered );

	}

	if ( !moved )
		return;

	event made = event_make ( on, event_kind::MOUSE_MOVED );

	made.x = x;
	made.y = y;
	made.modifiers = window_modifiers_now ( on );
	event_push ( made );

}

void os::window_note_button ( window* on, mouse_button which, bool down, int32_t x, int32_t y ) {

	uint32_t bit = 1u << static_cast < uint32_t > ( which );
	uint32_t before = on->input.buttons;

	if ( !down && !( before & bit ) )
		return;

	on->input.buttons = down ? before | bit : before & ~bit;
	on->input.mouse_x = x;
	on->input.mouse_y = y;

	if ( down && before == 0 && on->focused )
		SetCapture ( on->handle );
	else if ( !down && on->input.buttons == 0 && GetCapture ( ) == on->handle )
		ReleaseCapture ( );

	event made = event_make ( on, down ? event_kind::MOUSE_DOWN : event_kind::MOUSE_UP );

	made.button = which;
	made.x = x;
	made.y = y;
	made.modifiers = window_modifiers_now ( on );
	event_push ( made );

}

void os::window_heard_button ( window* on, mouse_button which, bool down, int32_t x, int32_t y ) {

	event_moment heard ( listening_time ( windows_now.system->heard, heard_kind::BUTTON, static_cast < uint32_t > ( which ), down, clock_now ( ) ) );

	window_note_button ( on, which, down, x, y );

}

void os::window_note_raw ( window* on, intptr_t raw ) {

	win32_raw_input got = { };
	uint32_t size = sizeof ( win32_raw_input );

	if ( !on->focused || GetRawInputData ( reinterpret_cast < void* > ( raw ), WIN32_RID_INPUT, &got, &size, sizeof ( win32_raw_header ) ) == 0xFFFFFFFFu )
		return;

	if ( got.header.type == WIN32_RIM_MOUSE )
		window_note_travel ( on, got.mouse.last_x, got.mouse.last_y, ( got.mouse.flags & WIN32_MOUSE_MOVE_ABSOLUTE ) != 0, ( got.mouse.flags & WIN32_MOUSE_VIRTUAL_DESKTOP ) != 0 );

}

void os::window_note_travel ( window* on, int32_t x, int32_t y, bool absolute, bool whole ) {

	if ( !absolute ) {

		window_note_motion ( on, x, y );

		return;

	}

	int32_t width = GetSystemMetrics ( whole ? WIN32_SM_CXVIRTUALSCREEN : WIN32_SM_CXSCREEN );
	int32_t height = GetSystemMetrics ( whole ? WIN32_SM_CYVIRTUALSCREEN : WIN32_SM_CYSCREEN );

	x = static_cast < int32_t > ( static_cast < int64_t > ( x ) * width / 65535 );
	y = static_cast < int32_t > ( static_cast < int64_t > ( y ) * height / 65535 );

	if ( on->input.raw_absolute )
		window_note_motion ( on, x - on->input.raw_x, y - on->input.raw_y );

	on->input.raw_absolute = true;
	on->input.raw_x = x;
	on->input.raw_y = y;

}

void os::window_note_files ( window* on, void* drop ) {

	if ( !drop )
		return;

	uint32_t count = DragQueryFileW ( drop, 0xFFFFFFFFu, nullptr, 0 );
	win32_point at = { };
	event made = event_make ( on, event_kind::FILES_DROPPED );
	stock::list < wchar_t > wide;

	DragQueryPoint ( drop, &at );
	made.x = at.x;
	made.y = at.y;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint32_t size = DragQueryFileW ( drop, i, nullptr, 0 );

		wide.resize ( static_cast < int32_t > ( size ) + 1 );
		size = DragQueryFileW ( drop, i, wide.data ( ), size + 1 );

		stock::text path = stock::narrow ( wide.data ( ), static_cast < int32_t > ( size ) );

		event_keep ( made, path.get ( ), path.size ( ) );

	}

	DragFinish ( drop );

	if ( made.count > 0 )
		event_push ( made );

}

void os::window_apply_capture ( window* on ) {

	bool should = on->input.capture_wanted && on->focused && !on->minimized;

	win32_point at = { };

	if ( should == on->input.capture_applied )
		return;

	on->input.capture_applied = should;

	if ( should ) {

		GetCursorPos ( &at );
		on->input.held_x = at.x;
		on->input.held_y = at.y;

		if ( at.x < on->x || at.y < on->y || at.x >= on->x + on->width || at.y >= on->y + on->height )
			at = { on->x + on->width / 2, on->y + on->height / 2 };

		win32_rect spot = { at.x, at.y, at.x + 1, at.y + 1 };

		ClipCursor ( &spot );
		window_apply_cursor ( on );

		return;

	}

	ClipCursor ( nullptr );
	SetCursorPos ( on->input.held_x, on->input.held_y );

	if ( GetCursorPos ( &at ) && WindowFromPoint ( at ) == on->handle )
		window_apply_cursor ( on );

}

void os::window_register_raw ( window* on, bool wanted ) {

	if ( wanted == on->input.raw_registered )
		return;

	win32_raw_device device = { };

	device.usage_page = 0x01;
	device.usage = 0x02;
	device.flags = wanted ? 0u : WIN32_RIDEV_REMOVE;
	device.target = wanted ? on->handle : nullptr;

	if ( !windows_now.system->heard.window )
		RegisterRawInputDevices ( &device, 1, sizeof ( win32_raw_device ) );

	on->input.raw_registered = wanted;
	on->input.raw_absolute = false;

}

void os::window_input_frame ( window* on ) {

	on->input.wheel_x = 0.0f;
	on->input.wheel_y = 0.0f;
	on->input.motion_x = 0;
	on->input.motion_y = 0;

	if ( !on->focused )
		return;

	if ( on->input.keys [ static_cast < int32_t > ( key::SHIFT_LEFT ) ] && !( GetKeyState ( WIN32_VK_LSHIFT ) & 0x8000 ) )
		window_note_key ( on, key::SHIFT_LEFT, false, key_code ( key::SHIFT_LEFT ) );

	if ( on->input.keys [ static_cast < int32_t > ( key::SHIFT_RIGHT ) ] && !( GetKeyState ( WIN32_VK_RSHIFT ) & 0x8000 ) )
		window_note_key ( on, key::SHIFT_RIGHT, false, key_code ( key::SHIFT_RIGHT ) );

}

#elif defined ( __linux__ )

uint32_t os::window_modifiers_now ( const window* on ) {

	const bool* keys = on->input.keys;
	uint32_t made = 0;

	if ( keys [ static_cast < int32_t > ( key::SHIFT_LEFT ) ] || keys [ static_cast < int32_t > ( key::SHIFT_RIGHT ) ] )
		made |= WINDOW_MODIFIER_SHIFT;

	if ( keys [ static_cast < int32_t > ( key::CONTROL_LEFT ) ] || keys [ static_cast < int32_t > ( key::CONTROL_RIGHT ) ] )
		made |= WINDOW_MODIFIER_CONTROL;

	if ( keys [ static_cast < int32_t > ( key::ALT_LEFT ) ] || keys [ static_cast < int32_t > ( key::ALT_RIGHT ) ] )
		made |= WINDOW_MODIFIER_ALT;

	if ( keys [ static_cast < int32_t > ( key::META_LEFT ) ] || keys [ static_cast < int32_t > ( key::META_RIGHT ) ] )
		made |= WINDOW_MODIFIER_META;

	return made;

}

void os::window_text_input ( window* on, bool enabled ) {

	if ( !on )
		return;

	on->input.text_enabled = enabled;

	if ( !enabled )
		compose_reset ( on->input.compose );

	if ( linux_windows_now.wayland )
		wayland_text_enable ( *linux_windows_now.wayland, on, enabled );
	else if ( linux_windows_now.link && linux_windows_now.xim )
		x11_xim_want ( *linux_windows_now.link, *linux_windows_now.xim, on, enabled );

}

void os::window_text_area ( window* on, int32_t x, int32_t y, int32_t width, int32_t height ) {

	if ( on && linux_windows_now.wayland )
		wayland_text_area ( *linux_windows_now.wayland, on, x, y, width, height );
	else if ( on && linux_windows_now.link && linux_windows_now.xim )
		x11_xim_place ( *linux_windows_now.link, *linux_windows_now.xim, on, x, y + height );

}

bool os::window_alt_graph_follows ( window* on, uint32_t message ) {

	return false;

}

bool os::window_input_message ( window* on, uint32_t message, uintptr_t wparam, intptr_t lparam, intptr_t& result ) {

	result = 0;

	return false;

}

int32_t os::window_ime_read_system ( void* context, uint32_t which, void* out, uint32_t size ) {

	return 0;

}

int32_t os::window_ime_read_now ( void* context, uint32_t which, void* out, uint32_t size ) {

	return window_ime_now.read ? window_ime_now.read ( context, which, out, size ) : 0;

}

stock::text os::window_composition_text ( void* context, uint32_t which ) {

	return stock::text ( );

}

void os::window_note_composition ( window* on, intptr_t flags ) {

}

void os::window_note_mouse_move ( window* on, int32_t x, int32_t y ) {

	bool moved = x != on->input.mouse_x || y != on->input.mouse_y;

	on->input.mouse_x = x;
	on->input.mouse_y = y;

	if ( !on->input.mouse_inside ) {

		on->input.mouse_inside = true;

		event entered = event_make ( on, event_kind::MOUSE_ENTERED );

		entered.x = x;
		entered.y = y;
		event_push ( entered );

	}

	if ( !moved )
		return;

	event made = event_make ( on, event_kind::MOUSE_MOVED );

	made.x = x;
	made.y = y;
	made.modifiers = window_modifiers_now ( on );
	event_push ( made );

}

void os::window_note_button ( window* on, mouse_button which, bool down, int32_t x, int32_t y ) {

	uint32_t bit = 1u << static_cast < uint32_t > ( which );
	uint32_t before = on->input.buttons;

	if ( !down && !( before & bit ) )
		return;

	on->input.buttons = down ? before | bit : before & ~bit;
	on->input.mouse_x = x;
	on->input.mouse_y = y;

	event made = event_make ( on, down ? event_kind::MOUSE_DOWN : event_kind::MOUSE_UP );

	made.button = which;
	made.x = x;
	made.y = y;
	made.modifiers = window_modifiers_now ( on );
	event_push ( made );

}

void os::window_note_raw ( window* on, intptr_t raw ) {

}

void os::window_note_travel ( window* on, int32_t x, int32_t y, bool absolute, bool whole ) {

}

void os::window_heard_button ( window* on, mouse_button which, bool down, int32_t x, int32_t y ) {

}

void os::window_note_files ( window* on, void* drop ) {

}

void os::window_apply_capture ( window* on ) {

	bool should = on->input.capture_wanted && on->focused && !on->minimized;

	if ( should == on->input.capture_applied )
		return;

	if ( should && !linux_window_hold ( on ) )
		return;

	if ( !should )
		linux_window_free ( );

	on->input.capture_applied = should;
	window_apply_cursor ( on );

}

void os::window_register_raw ( window* on, bool wanted ) {

	on->input.raw_registered = wanted;
	on->input.raw_absolute = false;

}

void os::window_input_frame ( window* on ) {

	on->input.wheel_x = 0.0f;
	on->input.wheel_y = 0.0f;
	on->input.motion_x = 0;
	on->input.motion_y = 0;
	window_apply_capture ( on );

}

#endif