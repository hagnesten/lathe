#include "os/window/window_feed/window_feed.h"
#include "os/windows/window/window.h"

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