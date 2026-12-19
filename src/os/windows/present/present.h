#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/windows/window/window.h"

#if defined ( _WIN32 )

#define WIN32_BITMAP_INFO_SIZE 40u

extern "C" {

	__declspec ( dllimport ) int32_t __stdcall SetDIBitsToDevice ( void* context, int32_t x, int32_t y, uint32_t width, uint32_t height, int32_t source_x, int32_t source_y, uint32_t first_line, uint32_t lines, const void* bits, const os::win32_bitmap_header* info, uint32_t usage );

	__declspec ( dllimport ) int32_t __stdcall GdiFlush ( );

}

#endif