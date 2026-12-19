#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( __linux__ )

#define X11_CHARSET_CELLS 8836
#define X11_CHARSET_HALVES 13

namespace os {

	extern const uint16_t x11_charset_jis [ X11_CHARSET_CELLS ];

	extern const uint16_t x11_charset_ksc [ X11_CHARSET_CELLS ];

	extern const uint16_t x11_charset_gb [ X11_CHARSET_CELLS ];

	extern const uint16_t x11_charset_halves [ X11_CHARSET_HALVES * 96 ];

	extern const uint16_t x11_charset_koi8 [ 128 ];

}

#endif