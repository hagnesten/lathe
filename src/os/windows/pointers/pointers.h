#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/windows/window/window.h"
#include "os/window/window_events/window_events.h"

#if defined ( _WIN32 )

#define WIN32_WM_POINTERUPDATE 0x0245u
#define WIN32_WM_POINTERDOWN 0x0246u
#define WIN32_WM_POINTERUP 0x0247u
#define WIN32_WM_POINTERCAPTURECHANGED 0x024Cu
#define WIN32_POINTER_TOUCH 2u
#define WIN32_POINTER_PEN 3u
#define WIN32_POINTER_IN_CONTACT 0x00000004u
#define WIN32_POINTER_CANCELED 0x00008000u
#define WIN32_POINTER_HISTORY_MOST 64
#define WIN32_POINTER_PRESSURE 1024.0f
#define WIN32_TOUCH_HAS_PRESSURE 0x00000004u
#define WIN32_PEN_BARREL 0x00000001u
#define WIN32_PEN_INVERTED 0x00000002u
#define WIN32_PEN_ERASER 0x00000004u
#define WIN32_PEN_HAS_PRESSURE 0x00000001u
#define WIN32_FEEDBACK_PRESS_AND_HOLD 7u

namespace os {

	struct win32_pointer {

		uint32_t type;
		uint32_t id;
		uint32_t frame;
		uint32_t flags;
		void* device;
		void* target;
		win32_point place;
		win32_point place_himetric;
		win32_point place_raw;
		win32_point place_himetric_raw;
		uint32_t time;
		uint32_t history;
		int32_t input_data;
		uint32_t keys;
		uint64_t count;
		int32_t button_change;

	};

	struct win32_pointer_touch {

		win32_pointer all;
		uint32_t flags;
		uint32_t mask;
		win32_rect area;
		win32_rect area_raw;
		uint32_t orientation;
		uint32_t pressure;

	};

	struct win32_pointer_pen {

		win32_pointer all;
		uint32_t flags;
		uint32_t mask;
		uint32_t pressure;
		uint32_t rotation;
		int32_t tilt_x;
		int32_t tilt_y;

	};

	static_assert ( sizeof ( win32_pointer ) == 96 && sizeof ( win32_pointer_touch ) == 144 && sizeof ( win32_pointer_pen ) == 120 );

	bool win32_pointer_message ( window* on, uint32_t message, uint32_t id );

	void win32_pointer_ready ( void* handle );

	void win32_pointer_note ( window* on, uint32_t message, const win32_pointer& from, contact made );

	contact win32_pointer_finger ( const win32_pointer_touch& from );

	contact win32_pointer_stylus ( const win32_pointer_pen& from );

}

extern "C" {

	__declspec ( dllimport ) int32_t __stdcall GetPointerType ( uint32_t id, uint32_t* type );

	__declspec ( dllimport ) int32_t __stdcall GetPointerTouchInfoHistory ( uint32_t id, uint32_t* count, os::win32_pointer_touch* out );

	__declspec ( dllimport ) int32_t __stdcall GetPointerPenInfoHistory ( uint32_t id, uint32_t* count, os::win32_pointer_pen* out );

	__declspec ( dllimport ) int32_t __stdcall SetWindowFeedbackSetting ( void* window, uint32_t which, uint32_t flags, uint32_t size, const void* value );

}

#endif