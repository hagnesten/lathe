#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_WINSTA_ALL_ACCESS 0x0000037Fu
#define WIN32_GENERIC_ALL 0x10000000u
#define WIN32_UOI_NAME 2

extern "C" {

	__declspec ( dllimport ) void* __stdcall CreateWindowStationW ( const wchar_t* name, uint32_t flags, uint32_t access, void* security );

	__declspec ( dllimport ) void* __stdcall GetProcessWindowStation ( );

	__declspec ( dllimport ) int32_t __stdcall SetProcessWindowStation ( void* station );

	__declspec ( dllimport ) int32_t __stdcall CloseWindowStation ( void* station );

	__declspec ( dllimport ) void* __stdcall CreateDesktopW ( const wchar_t* name, const wchar_t* device, void* mode, uint32_t flags, uint32_t access, void* security );

	__declspec ( dllimport ) void* __stdcall GetThreadDesktop ( uint32_t thread );

	__declspec ( dllimport ) int32_t __stdcall SetThreadDesktop ( void* desktop );

	__declspec ( dllimport ) int32_t __stdcall CloseDesktop ( void* desktop );

	__declspec ( dllimport ) int32_t __stdcall GetUserObjectInformationW ( void* object, int32_t index, void* out, uint32_t size, uint32_t* needed );

}

#endif