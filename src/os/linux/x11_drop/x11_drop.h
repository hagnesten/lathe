#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/linux/x11/x11.h"

#if defined ( __linux__ )

#define X11_DROP_VERSION 5u
#define X11_DROP_OLDEST 2u
#define X11_DROP_MORE_TYPES 0x1u
#define X11_DROP_ACCEPT 0x1u
#define X11_DROP_EVERY_MOVE 0x2u

namespace os {

	void x11_drop_start ( x11_link& link );

	void x11_drop_aware ( x11_link& link, uint32_t window );

	bool x11_drop_event ( x11_link& link, const uint8_t* event );

	bool x11_drop_offers_files ( x11_link& link, uint32_t source, const uint8_t* data );

	void x11_drop_place ( x11_link& link, uint32_t window, int32_t root_x, int32_t root_y );

	bool x11_drop_take ( x11_link& link, uint32_t window, uint32_t time );

	void x11_drop_message ( x11_link& link, uint32_t to, uint32_t type, const uint32_t* words );

	void x11_drop_forget ( x11_link& link );

}

#endif