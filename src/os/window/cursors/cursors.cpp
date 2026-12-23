#include "os/window/cursors/cursors.h"
#include "os/window/window/window.h"
#include "os/windows/window/window.h"
#include "os/linux/window/window.h"
#include "os/linux/x11_raw/x11_raw.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/containers/list/list.h"

#if defined ( _WIN32 )

os::cursor* os::cursor_make ( const uint32_t* pixels, int32_t width, int32_t height, int32_t hot_x, int32_t hot_y ) {

	if ( !pixels || width <= 0 || height <= 0 || width > 256 || height > 256 )
		return nullptr;

	win32_bitmap_header header = { };
	void* bits = nullptr;

	header.size = sizeof ( win32_bitmap_header );
	header.width = width;
	header.height = -height;
	header.planes = 1;
	header.bits_per_pixel = 32;
	header.compression = WIN32_BI_BITFIELDS;
	header.red_mask = 0x00FF0000u;
	header.green_mask = 0x0000FF00u;
	header.blue_mask = 0x000000FFu;
	header.alpha_mask = 0xFF000000u;

	void* screen = GetDC ( nullptr );
	void* color = CreateDIBSection ( screen, &header, 0, &bits, nullptr, 0 );

	ReleaseDC ( nullptr, screen );

	if ( !color || !bits ) {

		if ( color )
			DeleteObject ( color );

		return nullptr;

	}

	stock::list < uint8_t > clear;

	clear.fill ( ( width + 15 ) / 16 * 2 * height, 0 );
	stock::bytes_copy ( bits, pixels, static_cast < int64_t > ( width ) * height * 4 );

	void* mask = CreateBitmap ( width, height, 1, 1, clear.data ( ) );
	win32_icon_info info = { };

	info.icon = 0;
	info.hot_x = static_cast < uint32_t > ( stock::clamp ( hot_x, 0, width - 1 ) );
	info.hot_y = static_cast < uint32_t > ( stock::clamp ( hot_y, 0, height - 1 ) );
	info.mask = mask;
	info.color = color;

	void* handle = mask ? CreateIconIndirect ( &info ) : nullptr;

	DeleteObject ( color );

	if ( mask )
		DeleteObject ( mask );

	if ( !handle )
		return nullptr;

	cursor* made = stock::construct < cursor > ( stock::allocate ( sizeof ( cursor ), stock::memory_tag::WINDOW ) );

	made->handle = handle;
	made->width = width;
	made->height = height;
	made->hot_x = static_cast < int32_t > ( info.hot_x );
	made->hot_y = static_cast < int32_t > ( info.hot_y );

	return made;

}

void os::cursor_free ( cursor* freed ) {

	if ( !freed )
		return;

	if ( windows_now.system ) {

		for ( window* each : windows_now.system->open ) {

			if ( each->input.custom == freed ) {

				each->input.custom = nullptr;
				window_set_cursor ( each, cursor_shape::ARROW );

			}

		}

	}

	DestroyCursor ( freed->handle );
	stock::destruct ( freed );
	stock::release ( freed );

}

bool os::cursor_read ( const cursor* read, int32_t& width, int32_t& height, int32_t& hot_x, int32_t& hot_y ) {

	win32_icon_info info = { };
	win32_bitmap picture = { };

	if ( !read || !GetIconInfo ( read->handle, &info ) )
		return false;

	bool fine = GetObjectW ( info.color ? info.color : info.mask, sizeof ( win32_bitmap ), &picture ) != 0;

	width = picture.width;
	height = info.color ? picture.height : picture.height / 2;
	hot_x = static_cast < int32_t > ( info.hot_x );
	hot_y = static_cast < int32_t > ( info.hot_y );

	if ( info.color )
		DeleteObject ( info.color );

	if ( info.mask )
		DeleteObject ( info.mask );

	return fine;

}

void* os::cursor_system ( cursor_shape shape ) {

	uint32_t name = WIN32_IDC_ARROW;

	switch ( shape ) {

		case cursor_shape::TEXT: name = WIN32_IDC_IBEAM; break;
		case cursor_shape::HAND: name = WIN32_IDC_HAND; break;
		case cursor_shape::RESIZE_HORIZONTAL: name = WIN32_IDC_SIZEWE; break;
		case cursor_shape::RESIZE_VERTICAL: name = WIN32_IDC_SIZENS; break;
		case cursor_shape::RESIZE_DIAGONAL_DOWN: name = WIN32_IDC_SIZENWSE; break;
		case cursor_shape::RESIZE_DIAGONAL_UP: name = WIN32_IDC_SIZENESW; break;
		case cursor_shape::RESIZE_ALL: name = WIN32_IDC_SIZEALL; break;
		case cursor_shape::CROSSHAIR: name = WIN32_IDC_CROSS; break;
		case cursor_shape::WAIT: name = WIN32_IDC_WAIT; break;
		case cursor_shape::PROGRESS: name = WIN32_IDC_APPSTARTING; break;
		case cursor_shape::NOT_ALLOWED: name = WIN32_IDC_NO; break;
		case cursor_shape::HIDDEN: return nullptr;
		default: break;

	}

	return LoadCursorW ( nullptr, reinterpret_cast < const wchar_t* > ( static_cast < uintptr_t > ( name ) ) );

}

void os::window_set_cursor ( window* on, cursor_shape shape ) {

	if ( !on || shape < cursor_shape::ARROW || shape >= cursor_shape::COUNT )
		return;

	if ( shape == cursor_shape::CUSTOM && !on->input.custom )
		shape = cursor_shape::ARROW;

	on->input.shape = shape;

	win32_point at = { };

	if ( GetCursorPos ( &at ) && WindowFromPoint ( at ) == on->handle )
		window_apply_cursor ( on );

}

void os::window_set_custom_cursor ( window* on, cursor* chosen ) {

	if ( !on )
		return;

	on->input.custom = chosen;
	window_set_cursor ( on, chosen ? cursor_shape::CUSTOM : cursor_shape::ARROW );

}

void os::window_apply_cursor ( window* on ) {

	if ( on->input.capture_applied || on->input.shape == cursor_shape::HIDDEN )
		SetCursor ( nullptr );
	else if ( on->input.shape == cursor_shape::CUSTOM && on->input.custom )
		SetCursor ( on->input.custom->handle );
	else
		SetCursor ( cursor_system ( on->input.shape ) );

}

#elif defined ( __linux__ )

os::cursor* os::cursor_make ( const uint32_t* pixels, int32_t width, int32_t height, int32_t hot_x, int32_t hot_y ) {

	if ( !pixels || width <= 0 || height <= 0 || width > 256 || height > 256 )
		return nullptr;

	cursor* made = stock::construct < cursor > ( stock::allocate ( sizeof ( cursor ), stock::memory_tag::WINDOW ) );

	made->width = width;
	made->height = height;
	made->hot_x = hot_x;
	made->hot_y = hot_y;

	return made;

}

void os::cursor_free ( cursor* freed ) {

	if ( !freed )
		return;

	if ( windows_now.system ) {

		for ( window* each : windows_now.system->open ) {

			if ( each->input.custom == freed ) {

				each->input.custom = nullptr;
				window_set_cursor ( each, cursor_shape::ARROW );

			}

		}

	}

	stock::destruct ( freed );
	stock::release ( freed );

}

bool os::cursor_read ( const cursor* read, int32_t& width, int32_t& height, int32_t& hot_x, int32_t& hot_y ) {

	if ( !read )
		return false;

	width = read->width;
	height = read->height;
	hot_x = read->hot_x;
	hot_y = read->hot_y;

	return true;

}

void* os::cursor_system ( cursor_shape shape ) {

	if ( shape == cursor_shape::HIDDEN || shape == cursor_shape::CUSTOM || shape < cursor_shape::ARROW || shape >= cursor_shape::COUNT || !window_system_begin ( ) )
		return nullptr;

	if ( linux_windows_now.wayland )
		return reinterpret_cast < void* > ( static_cast < uintptr_t > ( wayland_shapes [ static_cast < int32_t > ( shape ) ] ) );

	if ( !linux_windows_now.link )
		return nullptr;

	return reinterpret_cast < void* > ( static_cast < uintptr_t > ( x11_cursor ( *linux_windows_now.link, static_cast < int32_t > ( shape ) ) ) );

}

void os::window_set_cursor ( window* on, cursor_shape shape ) {

	if ( !on || shape < cursor_shape::ARROW || shape >= cursor_shape::COUNT )
		return;

	if ( shape == cursor_shape::CUSTOM && !on->input.custom )
		shape = cursor_shape::ARROW;

	on->input.shape = shape;
	window_apply_cursor ( on );

}

void os::window_set_custom_cursor ( window* on, cursor* chosen ) {

	if ( !on )
		return;

	on->input.custom = chosen;
	window_set_cursor ( on, chosen ? cursor_shape::CUSTOM : cursor_shape::ARROW );

}

void os::window_apply_cursor ( window* on ) {

	if ( on && linux_windows_now.wayland ) {

		wayland_apply_cursor ( *linux_windows_now.wayland, on );

		return;

	}

	if ( !on || !linux_windows_now.link )
		return;

	cursor_shape shape = on->input.shape == cursor_shape::CUSTOM ? cursor_shape::ARROW : on->input.shape;
	uint32_t chosen = shape == cursor_shape::HIDDEN ? x11_blank_cursor ( *linux_windows_now.link ) : x11_cursor ( *linux_windows_now.link, static_cast < int32_t > ( shape ) );

	x11_begin ( *linux_windows_now.link, X11_CHANGE_ATTRIBUTES, 0, 4 );
	x11_put32 ( linux_windows_now.link->out, linux_window_id ( on ) );
	x11_put32 ( linux_windows_now.link->out, X11_WINDOW_CURSOR );
	x11_put32 ( linux_windows_now.link->out, chosen );
	x11_flush ( *linux_windows_now.link );

}

#endif