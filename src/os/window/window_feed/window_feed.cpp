#include "os/window/window_feed/window_feed.h"
#include "os/windows/window/window.h"

#if defined ( _WIN32 )

void os::window_feed_close ( window* to ) {

	if ( to )
		PostMessageW ( to->handle, WIN32_WM_CLOSE, 0, 0 );

}

void os::window_feed_size ( window* to, window_size_kind kind, int32_t width, int32_t height ) {

	if ( !to )
		return;

	uintptr_t how = kind == window_size_kind::MINIMIZED ? WIN32_SIZE_MINIMIZED : kind == window_size_kind::MAXIMIZED ? WIN32_SIZE_MAXIMIZED : WIN32_SIZE_RESTORED;
	intptr_t size = static_cast < intptr_t > ( ( static_cast < uint32_t > ( height ) & 0xFFFFu ) << 16 | ( static_cast < uint32_t > ( width ) & 0xFFFFu ) );

	PostMessageW ( to->handle, WIN32_WM_SIZE, how, size );

}

void os::window_feed_dpi ( window* to, uint32_t dpi ) {

	if ( !to )
		return;

	win32_rect outer = { };

	GetWindowRect ( to->handle, &outer );
	SendMessageW ( to->handle, WIN32_WM_DPICHANGED, static_cast < uintptr_t > ( dpi << 16 | dpi ), reinterpret_cast < intptr_t > ( &outer ) );

}

void os::window_feed_focus ( window* to, bool focused ) {

	if ( to )
		SendMessageW ( to->handle, focused ? WIN32_WM_SETFOCUS : WIN32_WM_KILLFOCUS, 0, 0 );

}

void os::window_feed_key ( window* to, key which, bool down ) {

	if ( !to )
		return;

	uint32_t code = key_code ( which );
	uint32_t extended = ( code & KEYS_EXTENDED ) != 0 ? 1u : 0u;
	uint32_t virtual_key = MapVirtualKeyExW ( ( code & 0xFFu ) | ( extended ? 0xE000u : 0u ), WIN32_MAPVK_VSC_TO_VK_EX, GetKeyboardLayout ( 0 ) );
	uint32_t flags = 1u | ( ( code & 0xFFu ) << 16 ) | ( extended << 24 ) | ( down ? 0u : 0xC0000000u );

	SendMessageW ( to->handle, down ? WIN32_WM_KEYDOWN : WIN32_WM_KEYUP, virtual_key, static_cast < intptr_t > ( flags ) );

}

void os::window_feed_text ( window* to, uint32_t unit ) {

	if ( to )
		SendMessageW ( to->handle, WIN32_WM_CHAR, unit, 1 );

}

void os::window_feed_mouse_move ( window* to, int32_t x, int32_t y ) {

	if ( to )
		SendMessageW ( to->handle, WIN32_WM_MOUSEMOVE, 0, static_cast < intptr_t > ( ( static_cast < uint32_t > ( y ) & 0xFFFFu ) << 16 | ( static_cast < uint32_t > ( x ) & 0xFFFFu ) ) );

}

void os::window_feed_button ( window* to, mouse_button which, bool down, int32_t x, int32_t y ) {

	if ( !to )
		return;

	intptr_t at = static_cast < intptr_t > ( ( static_cast < uint32_t > ( y ) & 0xFFFFu ) << 16 | ( static_cast < uint32_t > ( x ) & 0xFFFFu ) );
	uint32_t message = 0;
	uintptr_t extra = 0;

	if ( which == mouse_button::LEFT )
		message = down ? WIN32_WM_LBUTTONDOWN : WIN32_WM_LBUTTONUP;
	else if ( which == mouse_button::RIGHT )
		message = down ? WIN32_WM_RBUTTONDOWN : WIN32_WM_RBUTTONUP;
	else if ( which == mouse_button::MIDDLE )
		message = down ? WIN32_WM_MBUTTONDOWN : WIN32_WM_MBUTTONUP;
	else
		message = down ? WIN32_WM_XBUTTONDOWN : WIN32_WM_XBUTTONUP;

	if ( which == mouse_button::BACK )
		extra = 1u << 16;
	else if ( which == mouse_button::FORWARD )
		extra = 2u << 16;

	SendMessageW ( to->handle, message, extra, at );

}

void os::window_feed_wheel ( window* to, float steps, int32_t x, int32_t y ) {

	if ( !to )
		return;

	win32_point at = { x, y };
	int32_t amount = static_cast < int32_t > ( steps * static_cast < float > ( WIN32_WHEEL_DELTA ) );

	ClientToScreen ( to->handle, &at );
	SendMessageW ( to->handle, WIN32_WM_MOUSEWHEEL, static_cast < uintptr_t > ( ( static_cast < uint32_t > ( amount ) & 0xFFFFu ) << 16 ), static_cast < intptr_t > ( ( static_cast < uint32_t > ( at.y ) & 0xFFFFu ) << 16 | ( static_cast < uint32_t > ( at.x ) & 0xFFFFu ) ) );

}

#elif defined ( __linux__ )

void os::window_feed_close ( window* to ) {

	if ( to )
		event_push ( event_make ( to, event_kind::CLOSE_REQUESTED ) );

}

void os::window_feed_size ( window* to, window_size_kind kind, int32_t width, int32_t height ) {

	if ( to )
		window_note_size ( to, static_cast < uint32_t > ( kind ), width, height );

}

void os::window_feed_dpi ( window* to, uint32_t dpi ) {

	if ( to )
		window_note_dpi ( to, dpi );

}

void os::window_feed_focus ( window* to, bool focused ) {

	if ( to )
		window_note_focus ( to, focused );

}

void os::window_feed_key ( window* to, key which, bool down ) {

	if ( to && which > key::NONE && which < key::COUNT )
		window_note_key ( to, which, down, key_code ( which ) );

}

void os::window_feed_text ( window* to, uint32_t unit ) {

	if ( to )
		window_note_unit ( to, unit );

}

void os::window_feed_mouse_move ( window* to, int32_t x, int32_t y ) {

	if ( to )
		window_note_mouse_move ( to, x, y );

}

void os::window_feed_button ( window* to, mouse_button which, bool down, int32_t x, int32_t y ) {

	if ( to )
		window_note_button ( to, which, down, x, y );

}

void os::window_feed_wheel ( window* to, float steps, int32_t x, int32_t y ) {

	if ( to )
		window_note_wheel ( to, 0.0f, steps, x, y );

}

#endif