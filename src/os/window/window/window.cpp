#include "os/window/window/window.h"
#include "os/windows/window/window.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/utf/utf.h"

constinit os::window_state os::windows_now;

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

	if ( !caller ) {

		win32_message got = { };

		while ( PeekMessageW ( &got, nullptr, 0, 0, WIN32_PM_REMOVE ) ) {

			TranslateMessage ( &got );
			DispatchMessageW ( &got );

		}

		return;

	}

	system->caller_fiber = caller;
	system->on_pump = true;
	SwitchToFiber ( system->pump_fiber );
	system->on_pump = false;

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

	if ( closing->handle ) {

		SetWindowLongPtrW ( closing->handle, WIN32_GWLP_USERDATA, 0 );
		DestroyWindow ( closing->handle );

	}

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

void os::window_note_size ( window* sized, uint32_t kind, int32_t width, int32_t height ) {

	if ( kind == WIN32_SIZE_MINIMIZED ) {

		if ( !sized->minimized && sized->ready )
			event_push ( event_make ( sized, event_kind::MINIMIZED ) );

		sized->minimized = true;

		return;

	}

	bool was_minimized = sized->minimized;
	bool was_maximized = sized->maximized;

	sized->minimized = false;
	sized->maximized = kind == WIN32_SIZE_MAXIMIZED;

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

os::window* os::window_from_handle ( void* handle ) {

	return reinterpret_cast < window* > ( GetWindowLongPtrW ( handle, WIN32_GWLP_USERDATA ) );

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

	window* on = window_from_handle ( handle );

	if ( !on )
		return DefWindowProcW ( handle, message, wparam, lparam );

	int32_t low = static_cast < int16_t > ( static_cast < uint16_t > ( static_cast < uintptr_t > ( lparam ) & 0xFFFFu ) );
	int32_t high = static_cast < int16_t > ( static_cast < uint16_t > ( ( static_cast < uintptr_t > ( lparam ) >> 16 ) & 0xFFFFu ) );
	intptr_t answered = 0;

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