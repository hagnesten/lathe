#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/windows/kernel/kernel.h"

#if defined ( _WIN32 )

#define WIN32_STACK_SIZE_IS_RESERVATION 0x00010000u
#define WIN32_WAIT_DONE 0u
#define WIN32_WAIT_TIMEOUT 258u
#define WIN32_TLS_THREAD_ATTACH 2u
#define WIN32_TLS_THREAD_DETACH 3u
#define WIN32_PRIORITY_LOWEST -2
#define WIN32_PRIORITY_BELOW -1
#define WIN32_PRIORITY_NORMAL 0
#define WIN32_PRIORITY_ABOVE 1
#define WIN32_PRIORITY_HIGHEST 2

namespace os {

	typedef void ( __stdcall *win32_tls_callback ) ( void* module, uint32_t reason, void* reserved );

	struct win32_tls_directory {

		void* start;
		void* end;
		uint32_t* index;
		const win32_tls_callback* callbacks;
		uint32_t zero_fill;
		uint32_t characteristics;

	};

}

extern "C" {

	extern uint32_t _tls_index;

	extern char _tls_start;

	extern char _tls_end;

	extern const os::win32_tls_directory _tls_used;

	__declspec ( dllimport ) void* __stdcall GetCurrentThread ( );

	__declspec ( dllimport ) int32_t __stdcall SetThreadPriority ( void* thread, int32_t priority );

	__declspec ( dllimport ) int32_t __stdcall GetThreadPriority ( void* thread );

	__declspec ( dllimport ) uintptr_t __stdcall SetThreadAffinityMask ( void* thread, uintptr_t mask );

	__declspec ( dllimport ) uint32_t __stdcall GetCurrentProcessorNumber ( );

	__declspec ( dllimport ) int32_t __stdcall SetThreadDescription ( void* thread, const wchar_t* name );

	__declspec ( dllimport ) int32_t __stdcall GetThreadDescription ( void* thread, wchar_t** name );

	__declspec ( dllimport ) void* __stdcall LocalFree ( void* block );

	__declspec ( dllimport ) void __stdcall AcquireSRWLockShared ( os::win32_lock* lock );

	__declspec ( dllimport ) void __stdcall ReleaseSRWLockShared ( os::win32_lock* lock );

	__declspec ( dllimport ) uint8_t __stdcall TryAcquireSRWLockExclusive ( os::win32_lock* lock );

	__declspec ( dllimport ) uint8_t __stdcall TryAcquireSRWLockShared ( os::win32_lock* lock );

	__declspec ( dllimport ) int32_t __stdcall WaitOnAddress ( const void* address, void* compare, size_t size, uint32_t milliseconds );

	__declspec ( dllimport ) void __stdcall WakeByAddressSingle ( void* address );

	__declspec ( dllimport ) void __stdcall WakeByAddressAll ( void* address );

}

#endif