#include "os/windows/pointers/pointers.h"
#include "os/window/window/window.h"
#include "os/window/touching/touching.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"

#if defined ( _WIN32 )

bool os::win32_pointer_message ( window* on, uint32_t message, uint32_t id ) {

	uint32_t type = 0;
	uint32_t count = WIN32_POINTER_HISTORY_MOST;

	if ( message == WIN32_WM_POINTERCAPTURECHANGED ) {

		int32_t at = touching_find ( on->input.touch, id );

		if ( at == TOUCHING_NONE )
			return false;

		window_note_contact ( on, event_kind::CONTACT_CANCELED, contact ( on->input.touch.live [ at ] ) );

		return true;

	}

	if ( !GetPointerType ( id, &type ) || ( type != WIN32_POINTER_TOUCH && type != WIN32_POINTER_PEN ) )
		return false;

	if ( type == WIN32_POINTER_TOUCH ) {

		win32_pointer_touch got [ WIN32_POINTER_HISTORY_MOST ];

		if ( !GetPointerTouchInfoHistory ( id, &count, got ) )
			return false;

		for ( int32_t i = static_cast < int32_t > ( stock::min < uint32_t > ( count, WIN32_POINTER_HISTORY_MOST ) ) - 1; i >= 0; i-- )
			win32_pointer_note ( on, i == 0 ? message : WIN32_WM_POINTERUPDATE, got [ i ].all, win32_pointer_finger ( got [ i ] ) );

	} else {

		win32_pointer_pen got [ WIN32_POINTER_HISTORY_MOST ];

		if ( !GetPointerPenInfoHistory ( id, &count, got ) )
			return false;

		for ( int32_t i = static_cast < int32_t > ( stock::min < uint32_t > ( count, WIN32_POINTER_HISTORY_MOST ) ) - 1; i >= 0; i-- )
			win32_pointer_note ( on, i == 0 ? message : WIN32_WM_POINTERUPDATE, got [ i ].all, win32_pointer_stylus ( got [ i ] ) );

	}

	return true;

}

void os::win32_pointer_ready ( void* handle ) {

	const int32_t off = 0;

	SetWindowFeedbackSetting ( handle, WIN32_FEEDBACK_PRESS_AND_HOLD, 0, sizeof ( off ), &off );

}

void os::win32_pointer_note ( window* on, uint32_t message, const win32_pointer& from, contact made ) {

	int64_t now = clock_now ( );
	int64_t told = from.count > 0 ? clock_from_count ( static_cast < int64_t > ( from.count ) ) : now;
	event_moment heard ( stock::min ( told, now ) );
	win32_point place = from.place;
	bool canceled = ( from.flags & WIN32_POINTER_CANCELED ) != 0;

	ScreenToClient ( on->handle, &place );
	made.id = from.id;
	made.x = static_cast < float > ( place.x );
	made.y = static_cast < float > ( place.y );
	window_note_contact ( on, canceled ? event_kind::CONTACT_CANCELED : message == WIN32_WM_POINTERDOWN ? event_kind::CONTACT_DOWN : message == WIN32_WM_POINTERUP ? event_kind::CONTACT_UP : event_kind::CONTACT_MOVED, made );

}

os::contact os::win32_pointer_finger ( const win32_pointer_touch& from ) {

	contact made;

	made.pressure = ( from.mask & WIN32_TOUCH_HAS_PRESSURE ) != 0 ? static_cast < float > ( from.pressure ) / WIN32_POINTER_PRESSURE : 1.0f;

	return made;

}

os::contact os::win32_pointer_stylus ( const win32_pointer_pen& from ) {

	contact made;
	bool touches = ( from.all.flags & WIN32_POINTER_IN_CONTACT ) != 0;

	made.tool = ( from.flags & ( WIN32_PEN_INVERTED | WIN32_PEN_ERASER ) ) != 0 ? contact_tool::ERASER : contact_tool::PEN;
	made.barrel = ( from.flags & WIN32_PEN_BARREL ) != 0;
	made.pressure = ( from.mask & WIN32_PEN_HAS_PRESSURE ) != 0 ? static_cast < float > ( from.pressure ) / WIN32_POINTER_PRESSURE : touches ? 1.0f : 0.0f;
	made.tilt_x = static_cast < float > ( from.tilt_x );
	made.tilt_y = static_cast < float > ( from.tilt_y );
	made.twist = static_cast < float > ( from.rotation );

	return made;

}

#endif