#pragma once

#include "stock/essentials/integers/integers.h"

#define CONSOLE_PIPE_STEP 5000000ll

namespace os {

	void console_begin ( );

	void console_write ( const char* text, int64_t size );

	void console_error ( const char* text, int64_t size );

	int64_t console_read ( char* into, int64_t room );

	bool console_wait ( int64_t nanoseconds );

}