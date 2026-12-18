#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_PAGE_EXECUTE_READ 0x20u

extern "C" {

	__declspec ( dllimport ) int32_t __stdcall VirtualProtect ( void* at, size_t size, uint32_t protection, uint32_t* old_protection );

	__declspec ( dllimport ) int32_t __stdcall FlushInstructionCache ( void* process, const void* at, size_t size );

}

#endif