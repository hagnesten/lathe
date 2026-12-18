#pragma once

#include "stock/essentials/integers/integers.h"

namespace os {

	enum class known_library : int32_t {

		VULKAN

	};

	void* library_open ( const char* name );

	void* library_find ( void* library, const char* symbol );

	void library_close ( void* library );

	const char* library_name ( known_library which );

	bool library_support ( );

}