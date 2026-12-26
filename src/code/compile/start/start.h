#pragma once

#include "code/compile/link/linker/linker.h"

#define START_SYMBOL "lathe_start"
#define START_END_SYMBOL "lathe_end"
#define START_DLL "kernel32.dll"
#define START_IMPORTS 4

namespace code {

	extern const char* const start_imports [ START_IMPORTS ];

	extern const char* const start_windows;

	extern const char* const start_linux;

	extern const char* const start_linux_arm;

	extern const char* const start_shared;

	extern const char* const start_program;

	extern const char* const start_linux_program;

	extern const char* const start_linux_through;

	extern const char* const start_library;
	extern const char* const start_linux_library;

	bool start_make ( link_options& options, coff_object& out, problems& report );

	bool start_make_through ( link_options& options, coff_object& out, problems& report );

}