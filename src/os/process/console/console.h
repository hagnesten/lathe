#pragma once

#include "stock/essentials/integers/integers.h"

namespace os {

	void console_begin ( );

	void console_write ( const char* text, int64_t size );

	void console_error ( const char* text, int64_t size );

	int64_t console_read ( char* into, int64_t room );

}