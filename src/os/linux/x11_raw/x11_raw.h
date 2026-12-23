#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/x11/x11.h"

#if defined ( __linux__ )

#define X11_RAW_NAME "XInputExtension"
#define X11_RAW_SELECT_EVENTS 46
#define X11_RAW_QUERY_VERSION 47
#define X11_RAW_QUERY_DEVICE 48
#define X11_RAW_MASTERS 1u
#define X11_RAW_MOTION 17u
#define X11_RAW_DEVICE_HEAD 12
#define X11_RAW_VALUATOR 2u
#define X11_RAW_VALUATOR_SIZE 44
#define X11_RAW_ABSOLUTE 1u
#define X11_RAW_INPUT_ONLY 2

namespace os {

	bool x11_raw_start ( x11_link& link );

	bool x11_raw_hold ( x11_link& link, uint32_t window, int32_t x, int32_t y );

	void x11_raw_free ( x11_link& link );

	void x11_raw_select ( x11_link& link, bool on );

	void x11_raw_axes ( x11_link& link );

	void x11_raw_axes_read ( const uint8_t* reply, int64_t size, stock::list < x11_axis >& out );

	bool x11_raw_pack ( x11_link& link, const uint8_t* packet, int64_t size, uint8_t* event );

	double x11_raw_number ( const uint8_t* at );

	uint32_t x11_blank_cursor ( x11_link& link );

}

#endif