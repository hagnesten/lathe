#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_SHOW_NORMAL 1
#define WIN32_EXECUTE_FINE 32

extern "C" {

	__declspec ( dllimport ) void* __stdcall ShellExecuteW ( void* window, const wchar_t* verb, const wchar_t* file, const wchar_t* parameters, const wchar_t* folder, int32_t show );

}

#endif