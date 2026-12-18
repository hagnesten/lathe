#pragma once

#include "base/types/types.h"

namespace host {

	void* library_open ( const char* name );

	void* library_find ( void* library, const char* symbol );

	void library_close ( void* library );

}