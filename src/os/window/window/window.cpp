#include "os/window/window/window.h"
#include "os/windows/window/window.h"
#include "os/windows/frame/frame.h"
#include "os/windows/present/present.h"
#include "os/windows/pointers/pointers.h"
#include "os/windows/telling/telling.h"
#include "os/windows/clipboard/clipboard.h"
#include "os/window/clipboard/clipboard.h"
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

constinit os::window_state os::windows_now;

void os::window_note_size ( window* sized, uint32_t kind, int32_t width, int32_t height ) {

	if ( kind == WINDOW_SIZE_MINIMIZED ) {

		if ( !sized->minimized && sized->ready )
			event_push ( event_make ( sized, event_kind::MINIMIZED ) );

		sized->minimized = true;

		return;

	}

	bool was_minimized = sized->minimized;
	bool was_maximized = sized->maximized;

	sized->minimized = false;
	sized->maximized = kind == WINDOW_SIZE_MAXIMIZED;

	if ( sized->ready ) {

		if ( sized->maximized && !was_maximized )
			event_push ( event_make ( sized, event_kind::MAXIMIZED ) );
		else if ( was_minimized || ( was_maximized && !sized->maximized ) )
			event_push ( event_make ( sized, event_kind::RESTORED ) );

	}

	if ( width == sized->width && height == sized->height )
		return;

	sized->width = width;
	sized->height = height;

	if ( !sized->ready )
		return;

	event made = event_make ( sized, event_kind::RESIZED );

	made.width = width;
	made.height = height;
	event_push ( made );

}

void os::window_note_dpi ( window* changed, uint32_t dpi ) {

	if ( dpi == 0 || dpi == changed->dpi )
		return;

	changed->dpi = dpi;
	changed->scale = static_cast < float > ( dpi ) / 96.0f;

	if ( !changed->ready )
		return;

	event made = event_make ( changed, event_kind::DPI_CHANGED );

	made.code = dpi;
	made.scale = changed->scale;
	event_push ( made );

}

void os::window_note_focus ( window* changed, bool focused ) {

	if ( changed->focused == focused )
		return;

	changed->focused = focused;

	if ( !focused )
		window_release_input ( changed );

	window_apply_capture ( changed );
	event_push ( event_make ( changed, focused ? event_kind::FOCUS_GAINED : event_kind::FOCUS_LOST ) );

}

#if defined ( _WIN32 )

bool os::window_system_available ( ) {

	return true;

}

bool os::window_system_begin ( ) {

	if ( windows_now.system )
		return true;

	monitors_begin ( );

	if ( !windows_now.module )
		windows_now.module = GetModuleHandleW ( nullptr );

	if ( !windows_now.class_atom ) {

		win32_window_class made = { };

		made.size = sizeof ( win32_window_class );
		made.style = WIN32_CS_OWNDC;
		made.procedure = window_procedure;
		made.instance = windows_now.module;
		made.cursor = LoadCursorW ( nullptr, reinterpret_cast < const wchar_t* > ( static_cast < uintptr_t > ( WIN32_IDC_ARROW ) ) );
		made.class_name = L"lathe_window";
		windows_now.class_atom = RegisterClassExW ( &made );

		if ( !windows_now.class_atom )
			return false;

	}

	window_system* system = stock::construct < window_system > ( stock::allocate ( sizeof ( window_system ), stock::memory_tag::WINDOW ) );

	system->pump_fiber = CreateFiberEx ( 65536, WINDOW_FIBER_STACK, WIN32_FIBER_FLOAT_SWITCH, window_pump_loop, system );
	windows_now.system = system;
	events_begin ( );

	return true;

}

void os::window_system_end ( ) {

	window_system* system = windows_now.system;

	if ( !system )
		return;

	listening_stop ( system->heard );

	if ( system->pump_fiber )
		DeleteFiber ( system->pump_fiber );

	if ( system->converted )
		ConvertFiberToThread ( );

	events_end ( );
	stock::destruct ( system );
	stock::release ( system );
	windows_now.system = nullptr;

}

void* os::window_current_fiber ( ) {

	if ( !IsThreadAFiber ( ) ) {

		void* made = ConvertThreadToFiber ( nullptr );

		if ( made && windows_now.system )
			windows_now.system->converted = true;

		return made;

	}

	return reinterpret_cast < void* > ( static_cast < uintptr_t > ( __readgsqword ( WIN32_TEB_FIBER ) ) );

}

void __stdcall os::window_pump_loop ( void* given ) {

	window_system* system = static_cast < window_system* > ( given );

	for ( ; ; ) {

		win32_message got = { };

		while ( PeekMessageW ( &got, nullptr, 0, 0, WIN32_PM_REMOVE ) ) {

			TranslateMessage ( &got );
			DispatchMessageW ( &got );

		}

		system->yielded_inside = false;
		system->on_pump = false;
		SwitchToFiber ( system->caller_fiber );

	}

}

void os::window_pump ( ) {

	window_system* system = windows_now.system;

	if ( !system )
		return;

	events_settle ( );

	for ( window* each : system->open )
		window_input_frame ( each );

	void* caller = system->pump_fiber ? window_current_fiber ( ) : nullptr;
	int64_t began = clock_now ( );

	if ( !caller ) {

		win32_message got = { };

		while ( PeekMessageW ( &got, nullptr, 0, 0, WIN32_PM_REMOVE ) ) {

			TranslateMessage ( &got );
			DispatchMessageW ( &got );

		}

		window_take_heard ( *system, began );

		return;

	}

	system->caller_fiber = caller;
	system->on_pump = true;
	SwitchToFiber ( system->pump_fiber );
	system->on_pump = false;
	window_take_heard ( *system, began );

}

void os::window_take_heard ( window_system& system, int64_t began ) {

	stock::list < heard > travel;

	listening_forget ( system.heard, began - LISTENING_STALE );
	listening_take_motion ( system.heard, travel );

	for ( window* each : system.open ) {

		if ( !each->focused || !each->input.raw_registered )
			continue;

		for ( const heard& one : travel ) {

			event_moment heard ( one.time );

			window_note_travel ( each, one.x, one.y, one.absolute, one.whole );

		}

	}

}

void os::window_yield ( ) {

	window_system* system = windows_now.system;

	if ( !system || !system->on_pump || !system->caller_fiber )
		return;

	system->yielded_inside = true;
	system->on_pump = false;
	SwitchToFiber ( system->caller_fiber );

}

os::window* os::window_open ( const window_options& options ) {

	if ( !window_system_begin ( ) )
		return nullptr;

	window_system* system = windows_now.system;
	window* made = stock::construct < window > ( stock::allocate ( sizeof ( window ), stock::memory_tag::WINDOW ) );
	int32_t width = stock::max ( options.width, 1 );
	int32_t height = stock::max ( options.height, 1 );
	int32_t x = options.x;
	int32_t y = options.y;

	made->resizable = options.resizable;
	made->decorated = options.decorated;
	made->focusable = options.focusable;
	made->own_frame = options.own_frame && options.decorated;
	made->style = options.decorated ? WIN32_WS_CAPTION | WIN32_WS_SYSMENU | WIN32_WS_MINIMIZEBOX | ( options.resizable ? WIN32_WS_THICKFRAME | WIN32_WS_MAXIMIZEBOX : 0u ) : WIN32_WS_POPUP;
	made->extended_style = options.focusable ? 0u : WIN32_WS_EX_NOACTIVATE;

	if ( x == WINDOW_CENTERED || y == WINDOW_CENTERED ) {

		monitor primary = monitor_primary ( );

		if ( x == WINDOW_CENTERED )
			x = primary.work_x + ( primary.work_width - width ) / 2;

		if ( y == WINDOW_CENTERED )
			y = primary.work_y + ( primary.work_height - height ) / 2;

	}

	win32_point corner = { x, y };
	uint32_t dpi_x = 96;
	uint32_t dpi_y = 96;

	if ( GetDpiForMonitor ( MonitorFromPoint ( corner, WIN32_MONITOR_NEAREST ), WIN32_DPI_EFFECTIVE, &dpi_x, &dpi_y ) != 0 || dpi_x == 0 )
		dpi_x = 96;

	win32_rect outer = { x, y, x + width, y + height };
	stock::list < wchar_t > title;

	if ( !made->own_frame )
		AdjustWindowRectExForDpi ( &outer, made->style, 0, made->extended_style, dpi_x );

	stock::widen ( options.title ? options.title : "", options.title ? stock::length ( options.title ) : 0, title );

	void* handle = CreateWindowExW ( made->extended_style, reinterpret_cast < const wchar_t* > ( static_cast < uintptr_t > ( windows_now.class_atom ) ), title.data ( ), made->style, outer.left, outer.top, outer.right - outer.left, outer.bottom - outer.top, nullptr, nullptr, windows_now.module, made );

	if ( !handle ) {

		stock::destruct ( made );
		stock::release ( made );

		if ( system->open.empty ( ) )
			window_system_end ( );

		return nullptr;

	}

	system->open.push ( made );
	DragAcceptFiles ( handle, 1 );
	win32_pointer_ready ( handle );

	if ( made->own_frame ) {

		const win32_margins margins = { 0, 0, 1, 0 };

		DwmExtendFrameIntoClientArea ( handle, &margins );
		SetWindowPos ( handle, nullptr, 0, 0, 0, 0, WIN32_SWP_NOMOVE | WIN32_SWP_NOSIZE | WIN32_SWP_NOZORDER | WIN32_SWP_NOACTIVATE | WIN32_SWP_FRAMECHANGED | WIN32_SWP_NOOWNERZORDER );

	}

	window_read_client ( made );

	if ( made->width != width || made->height != height )
		window_resize ( made, width, height );

	if ( made->x != x || made->y != y )
		window_move ( made, x, y );

	if ( options.visible )
		window_place ( made, options.activate, options.behind );

	window_read_client ( made );
	made->ready = true;

	return made;

}

void os::window_close ( window* closing ) {

	window_system* system = windows_now.system;

	if ( !closing || !system )
		return;

	int32_t at = system->open.find ( closing );

	if ( at < 0 )
		return;

	system->open.remove ( at );
	closing->input.capture_wanted = false;
	closing->focused = false;
	window_apply_capture ( closing );
	window_register_raw ( closing, false );

	if ( GetCapture ( ) == closing->handle )
		ReleaseCapture ( );

	clipboard_closing ( closing );

	if ( closing->telling )
		telling_leave ( closing->handle );

	telling_close ( closing->telling );

	if ( closing->handle ) {

		SetWindowLongPtrW ( closing->handle, WIN32_GWLP_USERDATA, 0 );
		DestroyWindow ( closing->handle );

	}

	if ( closing->icon_big )
		DestroyIcon ( closing->icon_big );

	if ( closing->icon_small )
		DestroyIcon ( closing->icon_small );

	events_forget ( closing );
	stock::destruct ( closing );
	stock::release ( closing );

	for ( int32_t tries = 0; system->yielded_inside && tries < 64; tries++ )
		window_pump ( );

	if ( system->open.empty ( ) )
		window_system_end ( );

}

int32_t os::window_count ( ) {

	return windows_now.system ? windows_now.system->open.count ( ) : 0;

}

void os::window_place ( window* shown, bool activate, bool behind ) {

	if ( !shown )
		return;

	if ( activate && shown->focusable ) {

		ShowWindow ( shown->handle, WIN32_SW_SHOW );

		if ( behind )
			SetWindowPos ( shown->handle, WIN32_HWND_BOTTOM, 0, 0, 0, 0, WIN32_SWP_NOMOVE | WIN32_SWP_NOSIZE | WIN32_SWP_NOACTIVATE );

	} else {

		SetWindowPos ( shown->handle, behind ? WIN32_HWND_BOTTOM : WIN32_HWND_TOP, 0, 0, 0, 0, WIN32_SWP_NOMOVE | WIN32_SWP_NOSIZE | WIN32_SWP_NOACTIVATE | WIN32_SWP_SHOWWINDOW | WIN32_SWP_NOOWNERZORDER | ( behind ? 0u : WIN32_SWP_NOZORDER ) );

	}

	shown->visible = IsWindowVisible ( shown->handle ) != 0;

}

void os::window_show ( window* shown, bool activate ) {

	window_place ( shown, activate, false );

}

void os::window_hide ( window* hidden ) {

	if ( !hidden )
		return;

	SetWindowPos ( hidden->handle, nullptr, 0, 0, 0, 0, WIN32_SWP_NOMOVE | WIN32_SWP_NOSIZE | WIN32_SWP_NOACTIVATE | WIN32_SWP_NOZORDER | WIN32_SWP_HIDEWINDOW );
	hidden->visible = IsWindowVisible ( hidden->handle ) != 0;

}

void os::window_outer_size ( const window* of, int32_t width, int32_t height, uint32_t style, int32_t& outer_width, int32_t& outer_height, int32_t& left, int32_t& top ) {

	win32_rect outer = { 0, 0, width, height };

	if ( !of->own_frame || of->fullscreen )
		AdjustWindowRectExForDpi ( &outer, style, 0, of->extended_style, of->dpi );
	outer_width = outer.right - outer.left;
	outer_height = outer.bottom - outer.top;
	left = outer.left;
	top = outer.top;

}

void os::window_move ( window* moved, int32_t x, int32_t y ) {

	if ( !moved )
		return;

	int32_t outer_width = 0;
	int32_t outer_height = 0;
	int32_t left = 0;
	int32_t top = 0;

	window_outer_size ( moved, moved->width, moved->height, moved->style, outer_width, outer_height, left, top );
	SetWindowPos ( moved->handle, nullptr, x + left, y + top, 0, 0, WIN32_SWP_NOSIZE | WIN32_SWP_NOZORDER | WIN32_SWP_NOACTIVATE | WIN32_SWP_NOOWNERZORDER );

}

void os::window_resize ( window* resized, int32_t width, int32_t height ) {

	if ( !resized )
		return;

	int32_t outer_width = 0;
	int32_t outer_height = 0;
	int32_t left = 0;
	int32_t top = 0;

	window_outer_size ( resized, stock::max ( width, 1 ), stock::max ( height, 1 ), resized->style, outer_width, outer_height, left, top );
	SetWindowPos ( resized->handle, nullptr, 0, 0, outer_width, outer_height, WIN32_SWP_NOMOVE | WIN32_SWP_NOZORDER | WIN32_SWP_NOACTIVATE | WIN32_SWP_NOOWNERZORDER );

}

void os::window_minimize ( window* minimized ) {

	if ( minimized )
		ShowWindow ( minimized->handle, minimized->focused ? WIN32_SW_MINIMIZE : WIN32_SW_SHOWMINNOACTIVE );

}

void os::window_maximize ( window* maximized ) {

	if ( maximized )
		ShowWindow ( maximized->handle, WIN32_SW_MAXIMIZE );

}

void os::window_restore ( window* restored ) {

	if ( restored )
		ShowWindow ( restored->handle, restored->focused ? WIN32_SW_RESTORE : WIN32_SW_SHOWNOACTIVATE );

}

void os::window_set_title ( window* titled, const char* title ) {

	if ( !titled )
		return;

	stock::list < wchar_t > wide;

	stock::widen ( title ? title : "", title ? stock::length ( title ) : 0, wide );
	SetWindowTextW ( titled->handle, wide.data ( ) );

}

stock::text os::window_title ( const window* titled ) {

	if ( !titled )
		return stock::text ( );

	stock::list < wchar_t > wide;
	int32_t size = GetWindowTextLengthW ( titled->handle );

	if ( size <= 0 )
		return stock::text ( );

	wide.resize ( size + 1 );
	size = GetWindowTextW ( titled->handle, wide.data ( ), size + 1 );

	return stock::narrow ( wide.data ( ), size );

}

bool os::window_fullscreen ( window* filled, uint64_t monitor_id ) {

	if ( !filled )
		return false;

	monitor target;

	if ( monitor_id == 0 )
		target = window_monitor ( filled );
	else if ( !monitor_find ( monitor_id, target ) )
		return false;

	if ( target.width <= 0 || target.height <= 0 )
		return false;

	if ( !filled->fullscreen ) {

		win32_rect outer = { };

		filled->saved_maximized = filled->maximized;

		if ( filled->maximized )
			window_restore ( filled );

		GetWindowRect ( filled->handle, &outer );
		filled->saved_x = outer.left;
		filled->saved_y = outer.top;
		filled->saved_width = outer.right - outer.left;
		filled->saved_height = outer.bottom - outer.top;
		filled->saved_style = filled->style;

	}

	filled->fullscreen = true;
	filled->style = WIN32_WS_POPUP;
	SetWindowLongPtrW ( filled->handle, WIN32_GWL_STYLE, static_cast < intptr_t > ( filled->style | ( filled->visible ? WIN32_WS_VISIBLE : 0u ) ) );
	SetWindowPos ( filled->handle, nullptr, target.x, target.y, target.width, target.height, WIN32_SWP_NOZORDER | WIN32_SWP_NOACTIVATE | WIN32_SWP_FRAMECHANGED | WIN32_SWP_NOOWNERZORDER );

	return true;

}

void os::window_leave_fullscreen ( window* filled ) {

	if ( !filled || !filled->fullscreen )
		return;

	filled->fullscreen = false;
	filled->style = filled->saved_style;
	SetWindowLongPtrW ( filled->handle, WIN32_GWL_STYLE, static_cast < intptr_t > ( filled->style | ( filled->visible ? WIN32_WS_VISIBLE : 0u ) ) );
	SetWindowPos ( filled->handle, nullptr, filled->saved_x, filled->saved_y, filled->saved_width, filled->saved_height, WIN32_SWP_NOZORDER | WIN32_SWP_NOACTIVATE | WIN32_SWP_FRAMECHANGED | WIN32_SWP_NOOWNERZORDER );

	if ( filled->saved_maximized && filled->focused )
		window_maximize ( filled );

}

os::monitor os::window_monitor ( const window* on ) {

	monitor found;

	if ( on )
		monitor_read ( MonitorFromWindow ( on->handle, WIN32_MONITOR_NEAREST ), found );

	return found;

}

os::window_native os::window_native_handle ( const window* of ) {

	window_native native;

	if ( of ) {

		native.module = windows_now.module;
		native.handle = of->handle;

	}

	return native;

}

void os::window_read_client ( window* read ) {

	win32_rect area = { };
	win32_point origin = { 0, 0 };

	GetClientRect ( read->handle, &area );
	ClientToScreen ( read->handle, &origin );
	read->minimized = IsIconic ( read->handle ) != 0;
	read->maximized = IsZoomed ( read->handle ) != 0;
	read->visible = IsWindowVisible ( read->handle ) != 0;
	read->dpi = GetDpiForWindow ( read->handle );

	if ( read->dpi == 0 )
		read->dpi = 96;

	read->scale = static_cast < float > ( read->dpi ) / 96.0f;
	read->monitor_id = reinterpret_cast < uintptr_t > ( MonitorFromWindow ( read->handle, WIN32_MONITOR_NEAREST ) );

	if ( !read->minimized ) {

		read->x = origin.x;
		read->y = origin.y;
		read->width = area.right - area.left;
		read->height = area.bottom - area.top;

	}

}

void os::window_paint ( window* painted ) {

	void* context = GetDC ( painted->handle );

	if ( context ) {

		PatBlt ( context, 0, 0, painted->width, painted->height, WIN32_BLACKNESS );
		ReleaseDC ( painted->handle, context );

	}

	ValidateRect ( painted->handle, nullptr );

}

void os::window_note_move ( window* moved, int32_t x, int32_t y ) {

	if ( moved->minimized || IsIconic ( moved->handle ) )
		return;

	uint64_t monitor_id = reinterpret_cast < uintptr_t > ( MonitorFromWindow ( moved->handle, WIN32_MONITOR_NEAREST ) );

	if ( monitor_id != moved->monitor_id ) {

		moved->monitor_id = monitor_id;

		if ( moved->ready ) {

			event made = event_make ( moved, event_kind::MONITOR_CHANGED );

			made.code = static_cast < uint32_t > ( moved->dpi );
			made.scale = moved->scale;
			event_push ( made );

		}

	}

	if ( x == moved->x && y == moved->y )
		return;

	moved->x = x;
	moved->y = y;

	if ( !moved->ready )
		return;

	event made = event_make ( moved, event_kind::MOVED );

	made.x = x;
	made.y = y;
	event_push ( made );

}

os::window* os::window_from_handle ( void* handle ) {

	return reinterpret_cast < window* > ( GetWindowLongPtrW ( handle, WIN32_GWLP_USERDATA ) );

}

void os::window_caption ( window* on, int32_t height, const int32_t* holes, int32_t count ) {

	if ( !on )
		return;

	on->caption = stock::max ( height, 0 );
	on->caption_holes.clear ( );

	for ( int32_t i = 0; holes && i < count * 4; i++ )
		on->caption_holes.push ( holes [ i ] );

}

void os::window_frame_look ( window* on, bool dark, const float* border ) {

	if ( !on || !on->handle )
		return;

	uint32_t dark_on = dark ? 1u : 0u;
	uint32_t corners = WIN32_DWMWCP_ROUND;

	DwmSetWindowAttribute ( on->handle, WIN32_DWMWA_USE_IMMERSIVE_DARK_MODE, &dark_on, sizeof ( dark_on ) );
	DwmSetWindowAttribute ( on->handle, WIN32_DWMWA_WINDOW_CORNER_PREFERENCE, &corners, sizeof ( corners ) );

	if ( !border )
		return;

	uint32_t red = static_cast < uint32_t > ( stock::clamp ( border [ 0 ], 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t green = static_cast < uint32_t > ( stock::clamp ( border [ 1 ], 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t blue = static_cast < uint32_t > ( stock::clamp ( border [ 2 ], 0.0f, 1.0f ) * 255.0f + 0.5f );
	uint32_t color = red | ( green << 8 ) | ( blue << 16 );

	DwmSetWindowAttribute ( on->handle, WIN32_DWMWA_BORDER_COLOR, &color, sizeof ( color ) );

}

void* os::window_icon_make ( const uint32_t* pixels, int32_t size ) {

	if ( !pixels || size <= 0 || size > 256 )
		return nullptr;

	win32_bitmap_header header = { };
	void* bits = nullptr;

	header.size = sizeof ( win32_bitmap_header );
	header.width = size;
	header.height = -size;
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

	clear.fill ( ( size + 15 ) / 16 * 2 * size, 0 );
	stock::bytes_copy ( bits, pixels, static_cast < int64_t > ( size ) * size * 4 );

	void* mask = CreateBitmap ( size, size, 1, 1, clear.data ( ) );
	win32_icon_info info = { };

	info.icon = 1;
	info.mask = mask;
	info.color = color;

	void* handle = mask ? CreateIconIndirect ( &info ) : nullptr;

	DeleteObject ( color );

	if ( mask )
		DeleteObject ( mask );

	return handle;

}

bool os::window_set_icon ( window* on, const uint32_t* big, int32_t big_size, const uint32_t* small, int32_t small_size ) {

	if ( !on || !on->handle )
		return false;

	void* large = window_icon_make ( big, big_size );
	void* little = window_icon_make ( small, small_size );

	if ( !large || !little ) {

		if ( large )
			DestroyIcon ( large );

		if ( little )
			DestroyIcon ( little );

		return false;

	}

	SendMessageW ( on->handle, WIN32_WM_SETICON, WIN32_ICON_BIG, reinterpret_cast < intptr_t > ( large ) );
	SendMessageW ( on->handle, WIN32_WM_SETICON, WIN32_ICON_SMALL, reinterpret_cast < intptr_t > ( little ) );

	if ( on->icon_big )
		DestroyIcon ( on->icon_big );

	if ( on->icon_small )
		DestroyIcon ( on->icon_small );

	on->icon_big = large;
	on->icon_small = little;

	return true;

}

int32_t os::window_frame_thickness ( const window* of ) {

	uint32_t dpi = of && of->dpi ? of->dpi : 96u;

	return GetSystemMetricsForDpi ( WIN32_SM_CXSIZEFRAME, dpi ) + GetSystemMetricsForDpi ( WIN32_SM_CXPADDEDBORDER, dpi );

}

intptr_t os::window_hit ( window* on, int32_t screen_x, int32_t screen_y ) {

	win32_rect outer = { };
	win32_point origin = { 0, 0 };

	GetWindowRect ( on->handle, &outer );
	ClientToScreen ( on->handle, &origin );

	int32_t x = screen_x - outer.left;
	int32_t y = screen_y - outer.top;
	int32_t width = outer.right - outer.left;
	int32_t height = outer.bottom - outer.top;

	if ( on->resizable && !IsZoomed ( on->handle ) ) {

		int32_t edge = window_frame_thickness ( on );
		int32_t top_edge = stock::max ( edge / 2, 2 );
		bool left = x < edge;
		bool right = x >= width - edge;
		bool top = y < top_edge;
		bool bottom = y >= height - edge;

		if ( top && left )
			return WIN32_HTTOPLEFT;

		if ( top && right )
			return WIN32_HTTOPRIGHT;

		if ( bottom && left )
			return WIN32_HTBOTTOMLEFT;

		if ( bottom && right )
			return WIN32_HTBOTTOMRIGHT;

		if ( left )
			return WIN32_HTLEFT;

		if ( right )
			return WIN32_HTRIGHT;

		if ( top )
			return WIN32_HTTOP;

		if ( bottom )
			return WIN32_HTBOTTOM;

	}

	int32_t cx = screen_x - origin.x;
	int32_t cy = screen_y - origin.y;

	if ( cy < 0 || cy >= on->caption )
		return WIN32_HTCLIENT_AREA;

	for ( int32_t i = 0; i + 3 < on->caption_holes.count ( ); i += 4 ) {

		const int32_t* hole = on->caption_holes.data ( ) + i;

		if ( cx >= hole [ 0 ] && cy >= hole [ 1 ] && cx < hole [ 0 ] + hole [ 2 ] && cy < hole [ 1 ] + hole [ 3 ] )
			return WIN32_HTCLIENT_AREA;

	}

	return WIN32_HTCAPTION;

}

void os::window_system_menu ( window* on, int32_t screen_x, int32_t screen_y ) {

	if ( !on || !on->handle )
		return;

	void* menu = GetSystemMenu ( on->handle, 0 );

	if ( !menu )
		return;

	int32_t picked = TrackPopupMenu ( menu, WIN32_TPM_RETURNCMD | WIN32_TPM_RIGHTBUTTON, screen_x, screen_y, 0, on->handle, nullptr );

	if ( picked )
		PostMessageW ( on->handle, WIN32_WM_SYSCOMMAND_MESSAGE, static_cast < uintptr_t > ( picked ), 0 );

}

bool os::window_present ( window* on, const uint32_t* pixels, int32_t width, int32_t height ) {

	if ( !on || !on->handle || !pixels || width <= 0 || height <= 0 )
		return false;

	void* context = GetDC ( on->handle );
	win32_bitmap_header info = { };

	if ( !context )
		return false;

	info.size = WIN32_BITMAP_INFO_SIZE;
	info.width = width;
	info.height = -height;
	info.planes = 1;
	info.bits_per_pixel = 32;
	info.compression = 0;

	int32_t lines = SetDIBitsToDevice ( context, 0, 0, static_cast < uint32_t > ( width ), static_cast < uint32_t > ( height ), 0, 0, 0, static_cast < uint32_t > ( height ), pixels, &info, 0 );

	ReleaseDC ( on->handle, context );
	on->route = lines > 0 ? present_route::COPIED : present_route::NONE;

	return lines > 0;

}

bool os::window_present_readable ( ) {

	return true;

}

bool os::window_present_trial ( const uint32_t* pixels, int32_t width, int32_t height, bool shared, stock::list < uint32_t >& back, present_route& used ) {

	back.clear ( );
	used = present_route::NONE;

	if ( !pixels || width <= 0 || height <= 0 )
		return false;

	void* context = CreateCompatibleDC ( nullptr );
	win32_bitmap_header info = { };
	void* bits = nullptr;

	if ( !context )
		return false;

	info.size = WIN32_BITMAP_INFO_SIZE;
	info.width = width;
	info.height = -height;
	info.planes = 1;
	info.bits_per_pixel = 32;
	info.compression = 0;

	void* bitmap = CreateDIBSection ( context, &info, 0, &bits, nullptr, 0 );
	void* kept = bitmap ? SelectObject ( context, bitmap ) : nullptr;
	int32_t lines = bitmap && bits ? SetDIBitsToDevice ( context, 0, 0, static_cast < uint32_t > ( width ), static_cast < uint32_t > ( height ), 0, 0, 0, static_cast < uint32_t > ( height ), pixels, &info, 0 ) : 0;

	GdiFlush ( );

	if ( lines > 0 ) {

		back.resize ( width * height );
		stock::bytes_copy ( back.data ( ), bits, static_cast < int64_t > ( width ) * height * 4 );
		used = present_route::COPIED;

	}

	if ( kept )
		SelectObject ( context, kept );

	if ( bitmap )
		DeleteObject ( bitmap );

	DeleteDC ( context );

	return lines > 0;

}

intptr_t __stdcall os::window_procedure ( void* handle, uint32_t message, uintptr_t wparam, intptr_t lparam ) {

	if ( message == WIN32_WM_NCCREATE ) {

		const win32_create* made = reinterpret_cast < const win32_create* > ( lparam );
		window* opened = made ? static_cast < window* > ( made->given ) : nullptr;

		if ( opened ) {

			opened->handle = handle;
			SetWindowLongPtrW ( handle, WIN32_GWLP_USERDATA, reinterpret_cast < intptr_t > ( opened ) );

		}

		return DefWindowProcW ( handle, message, wparam, lparam );

	}

	intptr_t rendered = 0;

	if ( clipboard_message ( handle, message, wparam, rendered ) )
		return rendered;

	window* on = window_from_handle ( handle );

	if ( !on )
		return DefWindowProcW ( handle, message, wparam, lparam );

	int32_t low = static_cast < int16_t > ( static_cast < uint16_t > ( static_cast < uintptr_t > ( lparam ) & 0xFFFFu ) );
	int32_t high = static_cast < int16_t > ( static_cast < uint16_t > ( ( static_cast < uintptr_t > ( lparam ) >> 16 ) & 0xFFFFu ) );
	intptr_t answered = 0;

	if ( message == WIN32_WM_GETOBJECT && static_cast < int32_t > ( lparam ) == WIN32_TELLING_ROOT && !on->telling )
		on->telling = telling_open ( handle );

	if ( telling_message ( on->telling, message, wparam, lparam, answered ) )
		return answered;

	if ( window_input_message ( on, message, wparam, lparam, answered ) )
		return answered;

	switch ( message ) {

		case WIN32_WM_CLOSE:

			event_push ( event_make ( on, event_kind::CLOSE_REQUESTED ) );

			return 0;

		case WIN32_WM_NCDESTROY:

			SetWindowLongPtrW ( handle, WIN32_GWLP_USERDATA, 0 );

			break;

		case WIN32_WM_ERASEBKGND:

			return 1;

		case WIN32_WM_PAINT:

			window_paint ( on );

			return 0;

		case WIN32_WM_SIZE:

			window_note_size ( on, static_cast < uint32_t > ( wparam ), low & 0xFFFF, high & 0xFFFF );

			if ( on->sizing )
				window_yield ( );

			return 0;

		case WIN32_WM_MOVE:

			window_note_move ( on, low, high );

			if ( on->sizing )
				window_yield ( );

			return 0;

		case WIN32_WM_SETFOCUS:

			listening_start ( windows_now.system->heard );
			window_note_focus ( on, true );

			return 0;

		case WIN32_WM_KILLFOCUS:

			window_note_focus ( on, false );

			return 0;

		case WIN32_WM_DPICHANGED: {

			const win32_rect* suggested = reinterpret_cast < const win32_rect* > ( lparam );

			window_note_dpi ( on, static_cast < uint32_t > ( wparam & 0xFFFFu ) );

			if ( suggested && !on->fullscreen )
				SetWindowPos ( handle, nullptr, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top, WIN32_SWP_NOZORDER | WIN32_SWP_NOACTIVATE | WIN32_SWP_NOOWNERZORDER );

			return 0;

		}

		case WIN32_WM_DISPLAYCHANGE:

			event_push ( event_make ( on, event_kind::MONITORS_CHANGED ) );

			break;

		case WIN32_WM_SETTINGCHANGE:

			event_push ( event_make ( on, event_kind::APPEARANCE_CHANGED ) );

			break;

		case WIN32_WM_CLIPBOARDUPDATE:

			if ( on->clipboard_watched )
				event_push ( event_make ( on, event_kind::CLIPBOARD_CHANGED ) );

			return 0;

		case WIN32_WM_NCCALCSIZE:

			if ( on->own_frame && wparam && !on->fullscreen ) {

				win32_calc_size* sizes = reinterpret_cast < win32_calc_size* > ( lparam );

				if ( IsZoomed ( handle ) ) {

					int32_t inset = window_frame_thickness ( on );

					sizes->rects [ 0 ] [ 0 ] += inset;
					sizes->rects [ 0 ] [ 1 ] += inset;
					sizes->rects [ 0 ] [ 2 ] -= inset;
					sizes->rects [ 0 ] [ 3 ] -= inset;

				}

				return 0;

			}

			break;

		case WIN32_WM_NCHITTEST:

			if ( on->own_frame && !on->fullscreen )
				return window_hit ( on, low, high );

			break;

		case WIN32_WM_NCACTIVATE:

			if ( on->own_frame )
				return DefWindowProcW ( handle, message, wparam, -1 );

			break;

		case WIN32_WM_NCRBUTTONUP:

			if ( on->own_frame && wparam == WIN32_HTCAPTION ) {

				window_system_menu ( on, low, high );

				return 0;

			}

			break;

		case WIN32_WM_ENTERSIZEMOVE:
		case WIN32_WM_ENTERMENULOOP:

			on->sizing = true;
			SetTimer ( handle, WINDOW_MODAL_TIMER, WINDOW_MODAL_TICK, nullptr );

			break;

		case WIN32_WM_EXITSIZEMOVE:
		case WIN32_WM_EXITMENULOOP:

			on->sizing = false;
			KillTimer ( handle, WINDOW_MODAL_TIMER );

			break;

		case WIN32_WM_TIMER:

			if ( wparam == WINDOW_MODAL_TIMER ) {

				window_yield ( );

				return 0;

			}

			break;

		default:

			break;

	}

	return DefWindowProcW ( handle, message, wparam, lparam );

}

#elif defined ( __linux__ )

constinit os::linux_windows os::linux_windows_now;

bool os::window_system_available ( ) {

	return wayland_available ( ) || x11_available ( );

}

bool os::window_system_begin ( ) {

	if ( windows_now.system )
		return true;

	if ( wayland_available ( ) ) {

		wayland_link* wayland = stock::construct < wayland_link > ( stock::allocate ( sizeof ( wayland_link ), stock::memory_tag::WINDOW ) );
		stock::text why;

		if ( wayland_connect ( *wayland, why ) ) {

			linux_windows_now.wayland = wayland;
			linux_windows_now.dpi = 96;
			windows_now.system = stock::construct < window_system > ( stock::allocate ( sizeof ( window_system ), stock::memory_tag::WINDOW ) );
			windows_now.module = wayland;
			events_begin ( );

			return true;

		}

		stock::destruct ( wayland );
		stock::release ( wayland );

	}

	if ( !x11_available ( ) )
		return false;

	x11_link* link = stock::construct < x11_link > ( stock::allocate ( sizeof ( x11_link ), stock::memory_tag::WINDOW ) );
	stock::text why;

	if ( !x11_connect ( *link, why ) ) {

		stock::destruct ( link );
		stock::release ( link );

		return false;

	}

	window_system* system = stock::construct < window_system > ( stock::allocate ( sizeof ( window_system ), stock::memory_tag::WINDOW ) );

	linux_windows_now.link = link;
	linux_windows_now.dpi = static_cast < uint32_t > ( x11_dpi ( *link ) );
	linux_windows_now.monitors_known = false;
	linux_windows_now.monitors_changed = false;
	windows_now.system = system;
	windows_now.module = link;
	link->net_workarea = x11_atom ( *link, "_NET_WORKAREA" );
	link->net_desktop = x11_atom ( *link, "_NET_CURRENT_DESKTOP" );
	x11_watch ( *link, link->screen.root, X11_EVENT_PROPERTY );
	x11_randr_watch ( *link );
	x11_drop_start ( *link );

	x11_xim* xim = stock::construct < x11_xim > ( stock::allocate ( sizeof ( x11_xim ), stock::memory_tag::WINDOW ) );

	if ( x11_xim_start ( *link, *xim ) ) {

		linux_windows_now.xim = xim;

	} else {

		stock::destruct ( xim );
		stock::release ( xim );

	}

	events_begin ( );

	return true;

}

void os::window_system_end ( ) {

	window_system* system = windows_now.system;

	if ( !system )
		return;

	if ( linux_windows_now.xim ) {

		if ( linux_windows_now.link )
			x11_xim_stop ( *linux_windows_now.link, *linux_windows_now.xim );

		stock::destruct ( linux_windows_now.xim );
		stock::release ( linux_windows_now.xim );
		linux_windows_now.xim = nullptr;

	}

	if ( linux_windows_now.link ) {

		stock::list < uint8_t > reply;

		x11_reply ( *linux_windows_now.link, x11_begin ( *linux_windows_now.link, X11_GET_INPUT_FOCUS, 0, 1 ), reply );
		x11_disconnect ( *linux_windows_now.link );
		stock::destruct ( linux_windows_now.link );
		stock::release ( linux_windows_now.link );

	}

	if ( linux_windows_now.wayland ) {

		wayland_flush ( *linux_windows_now.wayland );
		wayland_disconnect ( *linux_windows_now.wayland );
		stock::destruct ( linux_windows_now.wayland );
		stock::release ( linux_windows_now.wayland );

	}

	events_end ( );
	stock::destruct ( system );
	stock::release ( system );
	linux_windows_now.link = nullptr;
	linux_windows_now.wayland = nullptr;

	if ( linux_windows_now.monitors ) {

		stock::destruct ( linux_windows_now.monitors );
		stock::release ( linux_windows_now.monitors );
		linux_windows_now.monitors = nullptr;

	}

	linux_windows_now.monitors_known = false;
	linux_windows_now.monitors_changed = false;
	compose_files_forget ( );
	windows_now.system = nullptr;
	windows_now.module = nullptr;

}

void* os::window_current_fiber ( ) {

	return nullptr;

}

void os::window_pump ( ) {

	window_system* system = windows_now.system;

	if ( system && linux_windows_now.wayland ) {

		events_settle ( );

		for ( window* each : system->open )
			window_input_frame ( each );

		wayland_pump ( *linux_windows_now.wayland );
		linux_monitors_settle ( );

		return;

	}

	if ( !system || !linux_windows_now.link )
		return;

	x11_link& link = *linux_windows_now.link;
	uint8_t event [ X11_EVENT_SIZE ];

	events_settle ( );

	for ( window* each : system->open )
		window_input_frame ( each );

	x11_flush ( link );
	x11_read ( link, 0 );

	while ( x11_next_event ( link, event ) )
		linux_window_event ( link, event );

	linux_monitors_settle ( );

	int64_t now = clock_now ( );

	for ( window* each : system->open ) {

		if ( each->size_held && now >= each->size_until ) {

			each->size_held = false;
			window_note_size ( each, each->minimized ? WINDOW_SIZE_MINIMIZED : each->maximized ? WINDOW_SIZE_MAXIMIZED : WINDOW_SIZE_RESTORED, each->held_width, each->held_height );

		}

		if ( each->place_held && now >= each->place_until ) {

			each->place_held = false;
			window_note_move ( each, each->held_x, each->held_y );

		}

	}

}

void os::window_yield ( ) {

}

os::window* os::window_open ( const window_options& options ) {

	if ( !window_system_begin ( ) )
		return nullptr;

	window_system* system = windows_now.system;

	if ( linux_windows_now.wayland ) {

		window* opened = wayland_window_open ( *linux_windows_now.wayland, options );

		system->open.push ( opened );

		if ( options.visible )
			window_place ( opened, options.activate, options.behind );

		opened->ready = true;

		return opened;

	}

	x11_link& link = *linux_windows_now.link;
	window* made = stock::construct < window > ( stock::allocate ( sizeof ( window ), stock::memory_tag::WINDOW ) );
	int32_t width = stock::max ( options.width, 1 );
	int32_t height = stock::max ( options.height, 1 );
	int32_t x = options.x;
	int32_t y = options.y;
	uint32_t id = x11_new_id ( link );
	uint32_t mask = X11_EVENT_KEY_PRESS | X11_EVENT_KEY_RELEASE | X11_EVENT_BUTTON_PRESS | X11_EVENT_BUTTON_RELEASE | X11_EVENT_ENTER | X11_EVENT_LEAVE | X11_EVENT_POINTER_MOTION | X11_EVENT_EXPOSURE | X11_EVENT_STRUCTURE | X11_EVENT_FOCUS | X11_EVENT_PROPERTY;

	if ( x == WINDOW_CENTERED || y == WINDOW_CENTERED ) {

		monitor primary = monitor_primary ( );

		if ( x == WINDOW_CENTERED )
			x = primary.work_x + ( primary.work_width - width ) / 2;

		if ( y == WINDOW_CENTERED )
			y = primary.work_y + ( primary.work_height - height ) / 2;

	}

	made->resizable = options.resizable;
	made->decorated = options.decorated;
	made->focusable = options.focusable;
	made->own_frame = options.own_frame && options.decorated;
	made->handle = reinterpret_cast < void* > ( static_cast < uintptr_t > ( id ) );
	made->x = x;
	made->y = y;
	made->width = width;
	made->height = height;
	made->dpi = linux_windows_now.dpi;

	stock::list < monitor > all;

	linux_monitors ( all );

	if ( !all.empty ( ) ) {

		const monitor& home = all [ monitors_nearest ( all, x, y, width, height ) ];

		made->monitor_id = home.id;
		made->dpi = static_cast < uint32_t > ( home.scale * 96.0f + 0.5f );

	}

	made->scale = static_cast < float > ( made->dpi ) / 96.0f;
	x11_begin ( link, X11_CREATE_WINDOW, link.screen.depth, 11 );
	x11_put32 ( link.out, id );
	x11_put32 ( link.out, link.screen.root );
	x11_put16 ( link.out, static_cast < uint32_t > ( x ) );
	x11_put16 ( link.out, static_cast < uint32_t > ( y ) );
	x11_put16 ( link.out, static_cast < uint32_t > ( width ) );
	x11_put16 ( link.out, static_cast < uint32_t > ( height ) );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 1 );
	x11_put32 ( link.out, 0 );
	x11_put32 ( link.out, X11_WINDOW_BACK_PIXEL | X11_WINDOW_BIT_GRAVITY | X11_WINDOW_EVENT_MASK );
	x11_put32 ( link.out, link.screen.black );
	x11_put32 ( link.out, 1 );
	x11_put32 ( link.out, mask );
	x11_change_property ( link, id, link.protocols, X11_ATOM_ATOM, 32, &link.delete_window, 1 );
	x11_drop_aware ( link, id );
	linux_window_hints ( link, made, x, y, width, height, options.activate && options.focusable );
	system->open.push ( made );
	window_set_title ( made, options.title );

	if ( options.visible )
		window_place ( made, options.activate, options.behind );

	if ( linux_windows_now.xim )
		x11_xim_want ( link, *linux_windows_now.xim, made, made->input.text_enabled );

	x11_flush ( link );
	made->ready = true;

	return made;

}

void os::window_close ( window* closing ) {

	window_system* system = windows_now.system;

	if ( !closing || !system )
		return;

	int32_t at = system->open.find ( closing );

	if ( at < 0 )
		return;

	system->open.remove ( at );
	closing->input.capture_wanted = false;
	window_apply_capture ( closing );

	if ( linux_windows_now.wayland )
		wayland_window_close ( *linux_windows_now.wayland, closing );
	else
		linux_frame_release ( closing );

	if ( linux_windows_now.link ) {

		if ( linux_windows_now.xim )
			x11_xim_forget ( *linux_windows_now.link, *linux_windows_now.xim, linux_window_id ( closing ) );

		x11_begin ( *linux_windows_now.link, X11_DESTROY_WINDOW, 0, 2 );
		x11_put32 ( linux_windows_now.link->out, linux_window_id ( closing ) );
		x11_flush ( *linux_windows_now.link );

	}

	events_forget ( closing );
	stock::destruct ( closing );
	stock::release ( closing );

	if ( system->open.empty ( ) )
		window_system_end ( );

}

int32_t os::window_count ( ) {

	return windows_now.system ? windows_now.system->open.count ( ) : 0;

}

void os::window_place ( window* shown, bool activate, bool behind ) {

	if ( shown && linux_windows_now.wayland ) {

		wayland_window_show ( *linux_windows_now.wayland, shown );

		return;

	}

	if ( !shown || !linux_windows_now.link )
		return;

	x11_link& link = *linux_windows_now.link;

	linux_window_hints ( link, shown, shown->x, shown->y, shown->width, shown->height, activate && shown->focusable );
	x11_begin ( link, X11_MAP_WINDOW, 0, 2 );
	x11_put32 ( link.out, linux_window_id ( shown ) );
	x11_flush ( link );
	shown->visible = true;

}

void os::window_show ( window* shown, bool activate ) {

	window_place ( shown, activate, false );

}

void os::window_hide ( window* hidden ) {

	if ( hidden && linux_windows_now.wayland ) {

		wayland_window_hide ( *linux_windows_now.wayland, hidden );

		return;

	}

	if ( !hidden || !linux_windows_now.link )
		return;

	x11_begin ( *linux_windows_now.link, X11_UNMAP_WINDOW, 0, 2 );
	x11_put32 ( linux_windows_now.link->out, linux_window_id ( hidden ) );
	x11_flush ( *linux_windows_now.link );
	hidden->visible = false;

}

void os::window_outer_size ( const window* of, int32_t width, int32_t height, uint32_t style, int32_t& outer_width, int32_t& outer_height, int32_t& left, int32_t& top ) {

	outer_width = width;
	outer_height = height;
	left = 0;
	top = 0;

}

void os::window_move ( window* moved, int32_t x, int32_t y ) {

	if ( moved && linux_windows_now.wayland ) {

		window_note_move ( moved, x, y );

		return;

	}

	if ( !moved || !linux_windows_now.link )
		return;

	const int32_t values [ 2 ] = { x, y };

	moved->asked_x = x;
	moved->asked_y = y;
	moved->place_until = clock_now ( ) + LINUX_STALE_SPAN;
	moved->place_held = false;

	x11_configure ( *linux_windows_now.link, linux_window_id ( moved ), X11_CONFIGURE_X | X11_CONFIGURE_Y, values, 2 );
	x11_flush ( *linux_windows_now.link );
	window_note_move ( moved, x, y );

}

void os::window_resize ( window* resized, int32_t width, int32_t height ) {

	if ( resized && linux_windows_now.wayland ) {

		wayland_window_size ( *linux_windows_now.wayland, resized, resized->maximized ? WINDOW_SIZE_MAXIMIZED : WINDOW_SIZE_RESTORED, width, height );

		return;

	}

	if ( !resized || !linux_windows_now.link )
		return;

	const int32_t values [ 2 ] = { stock::max ( width, 1 ), stock::max ( height, 1 ) };

	resized->asked_width = values [ 0 ];
	resized->asked_height = values [ 1 ];
	resized->size_until = clock_now ( ) + LINUX_STALE_SPAN;
	resized->size_held = false;

	x11_configure ( *linux_windows_now.link, linux_window_id ( resized ), X11_CONFIGURE_WIDTH | X11_CONFIGURE_HEIGHT, values, 2 );
	x11_flush ( *linux_windows_now.link );
	window_note_size ( resized, resized->maximized ? WINDOW_SIZE_MAXIMIZED : WINDOW_SIZE_RESTORED, values [ 0 ], values [ 1 ] );

}

void os::window_minimize ( window* minimized ) {

	if ( minimized && linux_windows_now.wayland ) {

		wayland_window_state ( *linux_windows_now.wayland, minimized, 13 );
		window_note_size ( minimized, WINDOW_SIZE_MINIMIZED, minimized->width, minimized->height );

		return;

	}

	if ( !minimized || !linux_windows_now.link )
		return;

	x11_link& link = *linux_windows_now.link;

	x11_begin ( link, X11_SEND_EVENT, 0, 11 );
	x11_put32 ( link.out, link.screen.root );
	x11_put32 ( link.out, 0x180000u );
	x11_put8 ( link.out, X11_CLIENT_MESSAGE );
	x11_put8 ( link.out, 32 );
	x11_put16 ( link.out, 0 );
	x11_put32 ( link.out, linux_window_id ( minimized ) );
	x11_put32 ( link.out, link.change_state );
	x11_put32 ( link.out, 3 );
	x11_put32 ( link.out, 0 );
	x11_put32 ( link.out, 0 );
	x11_put32 ( link.out, 0 );
	x11_put32 ( link.out, 0 );
	x11_flush ( link );
	window_note_size ( minimized, WINDOW_SIZE_MINIMIZED, minimized->width, minimized->height );

}

void os::window_maximize ( window* maximized ) {

	if ( maximized && linux_windows_now.wayland ) {

		wayland_window_state ( *linux_windows_now.wayland, maximized, 9 );

		return;

	}

	if ( !maximized || !linux_windows_now.link )
		return;

	x11_send_state ( *linux_windows_now.link, linux_window_id ( maximized ), true, linux_windows_now.link->net_maximized_horizontal, linux_windows_now.link->net_maximized_vertical );
	x11_flush ( *linux_windows_now.link );
	window_note_size ( maximized, WINDOW_SIZE_MAXIMIZED, maximized->width, maximized->height );

}

void os::window_restore ( window* restored ) {

	if ( restored && linux_windows_now.wayland ) {

		if ( restored->maximized )
			wayland_window_state ( *linux_windows_now.wayland, restored, 10 );
		else
			window_note_size ( restored, WINDOW_SIZE_RESTORED, restored->width, restored->height );

		return;

	}

	if ( !restored || !linux_windows_now.link )
		return;

	x11_link& link = *linux_windows_now.link;

	if ( restored->maximized )
		x11_send_state ( link, linux_window_id ( restored ), false, link.net_maximized_horizontal, link.net_maximized_vertical );

	if ( restored->minimized && restored->visible ) {

		x11_begin ( link, X11_MAP_WINDOW, 0, 2 );
		x11_put32 ( link.out, linux_window_id ( restored ) );

	}

	x11_flush ( link );
	window_note_size ( restored, WINDOW_SIZE_RESTORED, restored->width, restored->height );

}

void os::window_set_title ( window* titled, const char* title ) {

	if ( titled && linux_windows_now.wayland ) {

		wayland_window_title ( *linux_windows_now.wayland, titled, title );

		return;

	}

	if ( !titled || !linux_windows_now.link )
		return;

	x11_link& link = *linux_windows_now.link;
	int32_t size = title ? stock::length ( title ) : 0;

	x11_change_property ( link, linux_window_id ( titled ), link.net_name, link.utf8, 8, title, size );
	x11_change_property ( link, linux_window_id ( titled ), X11_ATOM_WM_NAME, link.utf8, 8, title, size );
	x11_flush ( link );

}

stock::text os::window_title ( const window* titled ) {

	stock::list < uint8_t > value;

	if ( titled && titled->presenter && linux_windows_now.wayland )
		return static_cast < const wayland_view* > ( titled->presenter )->title;

	if ( !titled || !linux_windows_now.link )
		return stock::text ( );

	if ( !x11_get_property ( *linux_windows_now.link, linux_window_id ( titled ), linux_windows_now.link->net_name, linux_windows_now.link->utf8, value ) )
		return stock::text ( );

	return stock::text ( reinterpret_cast < const char* > ( value.data ( ) ), value.count ( ) );

}

bool os::window_fullscreen ( window* filled, uint64_t monitor_id ) {

	if ( !filled || ( !linux_windows_now.link && !linux_windows_now.wayland ) )
		return false;

	monitor target;

	if ( monitor_id == 0 )
		target = window_monitor ( filled );
	else if ( !monitor_find ( monitor_id, target ) )
		return false;

	if ( target.width <= 0 || target.height <= 0 )
		return false;

	if ( linux_windows_now.wayland ) {

		if ( !filled->fullscreen ) {

			filled->saved_maximized = filled->maximized;
			filled->saved_x = filled->x;
			filled->saved_y = filled->y;
			filled->saved_width = filled->width;
			filled->saved_height = filled->height;

		}

		filled->fullscreen = true;
		wayland_window_state ( *linux_windows_now.wayland, filled, 11 );
		window_note_move ( filled, target.x, target.y );
		wayland_window_size ( *linux_windows_now.wayland, filled, WINDOW_SIZE_RESTORED, target.width, target.height );

		return true;

	}

	x11_link& link = *linux_windows_now.link;

	if ( !filled->fullscreen ) {

		filled->saved_maximized = filled->maximized;
		filled->saved_x = filled->x;
		filled->saved_y = filled->y;
		filled->saved_width = filled->width;
		filled->saved_height = filled->height;

	}

	filled->fullscreen = true;

	if ( filled->visible )
		x11_send_state ( link, linux_window_id ( filled ), true, link.net_fullscreen, 0 );
	else
		x11_change_property ( link, linux_window_id ( filled ), link.net_state, X11_ATOM_ATOM, 32, &link.net_fullscreen, 1 );

	window_move ( filled, target.x, target.y );
	window_resize ( filled, target.width, target.height );

	return true;

}

void os::window_leave_fullscreen ( window* filled ) {

	if ( filled && filled->fullscreen && linux_windows_now.wayland ) {

		filled->fullscreen = false;
		wayland_window_state ( *linux_windows_now.wayland, filled, 12 );
		window_note_move ( filled, filled->saved_x, filled->saved_y );
		wayland_window_size ( *linux_windows_now.wayland, filled, WINDOW_SIZE_RESTORED, filled->saved_width, filled->saved_height );

		return;

	}

	if ( !filled || !filled->fullscreen || !linux_windows_now.link )
		return;

	x11_link& link = *linux_windows_now.link;

	filled->fullscreen = false;

	if ( filled->visible )
		x11_send_state ( link, linux_window_id ( filled ), false, link.net_fullscreen, 0 );
	else
		x11_change_property ( link, linux_window_id ( filled ), link.net_state, X11_ATOM_ATOM, 32, nullptr, 0 );

	window_move ( filled, filled->saved_x, filled->saved_y );
	window_resize ( filled, filled->saved_width, filled->saved_height );

	if ( filled->saved_maximized && filled->focused )
		window_maximize ( filled );

}

os::monitor os::window_monitor ( const window* on ) {

	stock::list < monitor > all;

	if ( !on )
		return monitor ( );

	linux_monitors ( all );

	if ( all.empty ( ) )
		return monitor ( );

	for ( const monitor& one : all )
		if ( one.id == on->monitor_id )
			return one;

	return all [ linux_windows_now.wayland ? 0 : monitors_nearest ( all, on->x, on->y, on->width, on->height ) ];

}

os::window_native os::window_native_handle ( const window* of ) {

	window_native native;

	if ( of ) {

		native.module = windows_now.module;
		native.handle = of->handle;

	}

	return native;

}

void os::window_read_client ( window* read ) {

}

void os::window_paint ( window* painted ) {

}

void os::window_note_move ( window* moved, int32_t x, int32_t y ) {

	if ( moved->minimized || ( x == moved->x && y == moved->y ) )
		return;

	moved->x = x;
	moved->y = y;

	if ( linux_windows_now.link )
		linux_window_monitor ( moved );

	if ( !moved->ready )
		return;

	event made = event_make ( moved, event_kind::MOVED );

	made.x = x;
	made.y = y;
	event_push ( made );

}

os::window* os::window_from_handle ( void* handle ) {

	if ( !windows_now.system )
		return nullptr;

	for ( window* each : windows_now.system->open )
		if ( each->handle == handle )
			return each;

	return nullptr;

}

void os::window_caption ( window* on, int32_t height, const int32_t* holes, int32_t count ) {

	if ( !on )
		return;

	on->caption = stock::max ( height, 0 );
	on->caption_holes.clear ( );

	for ( int32_t i = 0; holes && i < count * 4; i++ )
		on->caption_holes.push ( holes [ i ] );

}

void os::window_frame_look ( window* on, bool dark, const float* border ) {

}

void* os::window_icon_make ( const uint32_t* pixels, int32_t size ) {

	return nullptr;

}

bool os::window_set_icon ( window* on, const uint32_t* big, int32_t big_size, const uint32_t* small, int32_t small_size ) {

	if ( on && linux_windows_now.wayland )
		return wayland_icon_set ( *linux_windows_now.wayland, on, big, big_size, small, small_size );

	if ( !on || !big || big_size <= 0 || !linux_windows_now.link )
		return false;

	x11_link& link = *linux_windows_now.link;
	stock::list < uint32_t > icon;
	uint32_t name = x11_atom ( link, "_NET_WM_ICON" );

	icon.push ( static_cast < uint32_t > ( big_size ) );
	icon.push ( static_cast < uint32_t > ( big_size ) );
	icon.add ( big, big_size * big_size );

	if ( small && small_size > 0 ) {

		icon.push ( static_cast < uint32_t > ( small_size ) );
		icon.push ( static_cast < uint32_t > ( small_size ) );
		icon.add ( small, small_size * small_size );

	}

	x11_change_property ( link, linux_window_id ( on ), name, X11_ATOM_CARDINAL, 32, icon.data ( ), icon.count ( ) );

	return name != 0 && x11_flush ( link );

}

int32_t os::window_frame_thickness ( const window* of ) {

	return 0;

}

intptr_t os::window_hit ( window* on, int32_t screen_x, int32_t screen_y ) {

	return 0;

}

void os::window_system_menu ( window* on, int32_t screen_x, int32_t screen_y ) {

}

bool os::window_present ( window* on, const uint32_t* pixels, int32_t width, int32_t height ) {

	if ( on && linux_windows_now.wayland ) {

		bool shown = wayland_window_present ( *linux_windows_now.wayland, on, pixels, width, height );

		on->route = shown ? present_route::SHARED : present_route::NONE;

		return shown;

	}

	if ( !on || !linux_windows_now.link || !pixels || width <= 0 || height <= 0 )
		return false;

	x11_link& link = *linux_windows_now.link;

	if ( !on->presenter && link.shm_major != 0 && !link.shm_broken ) {

		linux_frame* made = stock::construct < linux_frame > ( stock::allocate ( sizeof ( linux_frame ), stock::memory_tag::WINDOW ) );

		made->target = linux_window_id ( on );
		on->presenter = made;

	}

	if ( on->presenter && linux_frame_put ( link, *static_cast < linux_frame* > ( on->presenter ), pixels, width, height ) ) {

		on->route = present_route::SHARED;

		return true;

	}

	bool sent = x11_put_image ( link, linux_window_id ( on ), pixels, width, height );

	on->route = sent ? present_route::COPIED : present_route::NONE;

	return sent;

}

bool os::window_present_readable ( ) {

	return x11_available ( );

}

bool os::window_present_trial ( const uint32_t* pixels, int32_t width, int32_t height, bool shared, stock::list < uint32_t >& back, present_route& used ) {

	x11_link link;
	stock::text why;

	back.clear ( );
	used = present_route::NONE;

	if ( !pixels || width <= 0 || height <= 0 || width > 32767 || height > 32767 || !x11_available ( ) || !x11_connect ( link, why ) )
		return false;

	linux_frame frame;

	frame.target = x11_new_id ( link );
	x11_begin ( link, X11_CREATE_PIXMAP, link.screen.depth, 4 );
	x11_put32 ( link.out, frame.target );
	x11_put32 ( link.out, link.screen.root );
	x11_put16 ( link.out, static_cast < uint32_t > ( width ) );
	x11_put16 ( link.out, static_cast < uint32_t > ( height ) );

	if ( shared && linux_frame_put ( link, frame, pixels, width, height ) )
		used = present_route::SHARED;
	else if ( x11_put_image ( link, frame.target, pixels, width, height ) )
		used = present_route::COPIED;

	bool fine = used != present_route::NONE && x11_get_image ( link, frame.target, width, height, back );

	linux_frame_drop ( link, frame );
	x11_begin ( link, X11_FREE_PIXMAP, 0, 2 );
	x11_put32 ( link.out, frame.target );
	x11_flush ( link );
	x11_disconnect ( link );

	return fine;

}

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