#pragma once

#include "stock/essentials/integers/integers.h"

namespace os {

	void* library_open ( const char* name );

	void* library_find ( void* library, const char* symbol );

	void library_close ( void* library );

}