#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

namespace os {

	struct win32_memory_status {

		uint32_t length;
		uint32_t load;
		uint64_t total_physical;
		uint64_t available_physical;
		uint64_t total_page_file;
		uint64_t available_page_file;
		uint64_t total_virtual;
		uint64_t available_virtual;
		uint64_t available_extended_virtual;

	};

}

extern "C" {

	__declspec ( dllimport ) int32_t __stdcall GlobalMemoryStatusEx ( os::win32_memory_status* status );

}

#endif