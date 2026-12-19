#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#if defined ( __linux__ )

#define X11_TEXT_ASCII 0
#define X11_TEXT_ROMAN 1
#define X11_TEXT_LATIN 2
#define X11_TEXT_KANA 3
#define X11_TEXT_GB 4
#define X11_TEXT_JIS 5
#define X11_TEXT_KSC 6
#define X11_TEXT_HALF 16
#define X11_TEXT_HALF_FINALS "BCDLGFHMVY_bf"

namespace os {

	bool x11_compound_read ( const uint8_t* bytes, int32_t size, stock::text& out );

	int32_t x11_compound_escape ( const uint8_t* bytes, int32_t size, int32_t at, int32_t& left, int32_t& right, stock::list < char >& made, bool& fine );

	uint32_t x11_compound_single ( int32_t set, uint8_t letter );

	uint32_t x11_compound_double ( int32_t set, uint8_t first, uint8_t second );

	void x11_compound_put ( stock::list < char >& made, uint32_t code );

}

#endif