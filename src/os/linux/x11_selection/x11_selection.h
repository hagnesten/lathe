#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/linux/x11/x11.h"

#if defined ( __linux__ )

#define X11_PROPERTY_NEW 0
#define X11_PROPERTY_DELETED 1
#define X11_PROPERTY_WORDS 0x40000u
#define X11_PASTE_MOST 67108864ll
#define X11_INCR_CHUNK 65536ll
#define X11_TRANSFER_SPAN 5000000000ll
#define X11_FIXES_NAME "XFIXES"
#define X11_FIXES_QUERY_VERSION 0
#define X11_FIXES_SELECT_SELECTION_INPUT 2
#define X11_FIXES_SELECTION_MASK 7u

namespace os {

	bool x11_fixes_start ( x11_link& link );

	void x11_fixes_watch ( x11_link& link, uint32_t window, uint32_t selection, bool watching );

	bool x11_fixes_event ( const x11_link& link, const uint8_t* event );

	uint32_t x11_selection_owner ( x11_link& link, uint32_t selection );

	void x11_selection_own ( x11_link& link, uint32_t window, uint32_t selection );

	bool x11_selection_fetch ( x11_link& link, uint32_t window, uint32_t selection, stock::text& out );

	bool x11_selection_convert ( x11_link& link, uint32_t window, uint32_t selection, uint32_t target, stock::list < uint8_t >& out, uint32_t& kind );

	bool x11_selection_convert_at ( x11_link& link, uint32_t window, uint32_t selection, uint32_t target, uint32_t time, stock::list < uint8_t >& out, uint32_t& kind );

	bool x11_property_take ( x11_link& link, uint32_t window, uint32_t property, stock::list < uint8_t >& value, uint32_t& kind );

	bool x11_property_wait ( x11_link& link, uint32_t window, uint32_t property, uint8_t state, int64_t nanoseconds );

	void x11_selection_answer ( x11_link& link, const uint8_t* request, const char* letters, int64_t size );

	bool x11_selection_step ( x11_link& link, const uint8_t* event );

	void x11_watch ( x11_link& link, uint32_t window, uint32_t mask );

	void x11_latin_to_utf8 ( const uint8_t* bytes, int32_t size, stock::text& out );

	void x11_utf8_to_latin ( const char* letters, int64_t size, stock::list < char >& out );

}

#endif