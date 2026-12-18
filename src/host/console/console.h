#pragma once

#include "base/types/types.h"

namespace host {

	void console_begin ( );

	void console_write ( const char* text, int64_t size );

	void console_error ( const char* text, int64_t size );

}