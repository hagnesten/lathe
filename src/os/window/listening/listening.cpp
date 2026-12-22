#include "os/window/listening/listening.h"
#include "os/windows/window/window.h"
#include "os/windows/clipboard/clipboard.h"
#include "os/time/clock/clock.h"
#include "os/window/keys/keys.h"
#include "os/window/window_events/window_events.h"
#include "stock/math/scalar/scalar.h"

void os::listening_add ( listener& of, const heard& one ) {

	lock_hold held ( of.guard );

	if ( of.waiting.count ( ) < LISTENING_MOST ) {

		of.waiting.push ( one );

		return;

	}

	heard& last = of.waiting.back ( );

	if ( one.kind == heard_kind::MOTION && last.kind == heard_kind::MOTION && !one.absolute && !last.absolute ) {

		last.x += one.x;
		last.y += one.y;

	}

}

int64_t os::listening_time ( listener& of, heard_kind kind, uint32_t code, bool down, int64_t now ) {

	if ( code >= LISTENING_CODES )
		return now;

	lock_hold held ( of.guard );
	int64_t& told = of.told [ kind == heard_kind::BUTTON ? 1 : 0 ] [ code ] [ down ? 1 : 0 ];
	int64_t time = now;

	for ( int32_t i = 0; i < of.waiting.count ( ); i++ ) {

		const heard& one = of.waiting [ i ];

		if ( one.kind != kind || one.code != code || one.down != down || one.time <= told + LISTENING_APART )
			continue;

		time = stock::min ( one.time, now );
		of.waiting.remove ( i );

		break;

	}

	told = time;

	return time;

}

void os::listening_take_motion ( listener& of, stock::list < heard >& out ) {

	lock_hold held ( of.guard );
	int32_t kept = 0;

	out.clear ( );

	for ( const heard& one : of.waiting ) {

		if ( one.kind == heard_kind::MOTION )
			out.push ( one );
		else
			of.waiting [ kept++ ] = one;

	}

	of.waiting.cut ( kept );

}

void os::listening_forget ( listener& of, int64_t before ) {

	lock_hold held ( of.guard );
	int32_t kept = 0;

	for ( const heard& one : of.waiting )
		if ( one.time >= before )
			of.waiting [ kept++ ] = one;

	of.waiting.cut ( kept );

}

#if defined ( _WIN32 )

bool os::listening_start ( listener& of ) {

	if ( of.runner.started ( ) )
		return of.window != nullptr;

	thread_settings how;

	how.name = "input";
	how.priority = thread_priority::HIGHEST;
	of.ready.reset ( );

	if ( !of.runner.start ( listening_run, &of, how ) )
		return false;

	of.ready.wait ( );

	return of.window != nullptr;

}

void os::listening_stop ( listener& of ) {

	if ( of.window )
		PostMessageW ( of.window, WIN32_WM_CLOSE, 0, 0 );

	if ( of.runner.started ( ) )
		of.runner.join ( );

	of.window = nullptr;

}

void os::listening_run ( void* given ) {

	listener& of = *static_cast < listener* > ( given );
	void* window = CreateWindowExW ( 0, L"Message", nullptr, 0, 0, 0, 0, 0, WIN32_HWND_MESSAGE, nullptr, nullptr, nullptr );
	win32_raw_device devices [ 2 ] = { { 0x01, 0x02, 0, window }, { 0x01, 0x06, 0, window } };
	bool fine = window && RegisterRawInputDevices ( devices, 2, sizeof ( win32_raw_device ) );
	win32_message got = { };

	of.window = fine ? window : nullptr;
	of.ready.set ( );

	while ( fine && GetMessageW ( &got, nullptr, 0, 0 ) > 0 && got.message != WIN32_WM_CLOSE ) {

		if ( got.message == WIN32_WM_INPUT )
			listening_input ( of, reinterpret_cast < void* > ( got.lparam ), clock_now ( ) );

		DispatchMessageW ( &got );

	}

	if ( window )
		DestroyWindow ( window );

}

void os::listening_input ( listener& of, void* raw, int64_t now ) {

	const uint32_t buttons [ 5 ] = { WIN32_RAW_LEFT, WIN32_RAW_RIGHT, WIN32_RAW_MIDDLE, WIN32_RAW_BACK, WIN32_RAW_FORWARD };
	win32_raw_input got = { };
	uint32_t size = sizeof ( win32_raw_input );
	heard one;

	if ( GetRawInputData ( raw, WIN32_RID_INPUT, &got, &size, sizeof ( win32_raw_header ) ) == 0xFFFFFFFFu )
		return;

	one.time = now;

	if ( got.header.type == WIN32_RIM_KEYBOARD ) {

		one.code = ( got.keyboard.code & 0xFFu ) | ( got.keyboard.flags & WIN32_RAW_KEY_E0 ? KEYS_EXTENDED : 0u );
		one.down = !( got.keyboard.flags & WIN32_RAW_KEY_UP );
		listening_add ( of, one );

		return;

	}

	if ( got.header.type != WIN32_RIM_MOUSE )
		return;

	one.kind = heard_kind::BUTTON;

	for ( uint32_t i = 0; i < 5; i++ ) {

		uint32_t which = i < 2 && GetSystemMetrics ( WIN32_SM_SWAPBUTTON ) ? 1 - i : i;

		one.code = which;

		if ( got.mouse.button_flags & buttons [ i ] ) {

			one.down = true;
			listening_add ( of, one );

		}

		if ( got.mouse.button_flags & ( buttons [ i ] << 1 ) ) {

			one.down = false;
			listening_add ( of, one );

		}

	}

	one = heard ( );
	one.time = now;
	one.kind = heard_kind::MOTION;
	one.x = got.mouse.last_x;
	one.y = got.mouse.last_y;
	one.absolute = ( got.mouse.flags & WIN32_MOUSE_MOVE_ABSOLUTE ) != 0;
	one.whole = ( got.mouse.flags & WIN32_MOUSE_VIRTUAL_DESKTOP ) != 0;

	if ( one.absolute || one.x != 0 || one.y != 0 )
		listening_add ( of, one );

}

#elif defined ( __linux__ )

bool os::listening_start ( listener& of ) {

	return false;

}

void os::listening_stop ( listener& of ) {

}

void os::listening_run ( void* given ) {

}

void os::listening_input ( listener& of, void* raw, int64_t now ) {

}

#endif