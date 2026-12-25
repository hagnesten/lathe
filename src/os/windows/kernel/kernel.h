#pragma once

#include "stock/essentials/integers/integers.h"

#if defined ( _WIN32 )

#define WIN32_FILE_TYPE_PIPE 3u
#define WIN32_STD_INPUT 0xFFFFFFF6u
#define WIN32_STD_OUTPUT 0xFFFFFFF5u
#define WIN32_STD_ERROR 0xFFFFFFF4u
#define WIN32_PARENT_CONSOLE 0xFFFFFFFFu
#define WIN32_CONSOLE_CLOSE 2u
#define WIN32_MEM_COMMIT 0x1000u
#define WIN32_MEM_RESERVE 0x2000u
#define WIN32_MEM_DECOMMIT 0x4000u
#define WIN32_MEM_RELEASE 0x8000u
#define WIN32_PAGE_NOACCESS 0x01u
#define WIN32_PAGE_READWRITE 0x04u
#define WIN32_CODE_PAGE_UTF8 65001u
#define WIN32_INFINITE 0xFFFFFFFFu
#define WIN32_WAIT_TAKEN 0u
#define WIN32_WAIT_ABANDONED 0x80u
#define WIN32_GENERIC_READ 0x80000000u
#define WIN32_GENERIC_WRITE 0x40000000u
#define WIN32_SHARE_READ 0x1u
#define WIN32_SHARE_WRITE 0x2u
#define WIN32_SHARE_DELETE 0x4u
#define WIN32_CREATE_ALWAYS 2u
#define WIN32_OPEN_EXISTING 3u
#define WIN32_OPEN_ALWAYS 4u
#define WIN32_ATTRIBUTE_DIRECTORY 0x10u
#define WIN32_ATTRIBUTE_NORMAL 0x80u
#define WIN32_ATTRIBUTES_INVALID 0xFFFFFFFFu
#define WIN32_FLAG_BACKUP_SEMANTICS 0x02000000u
#define WIN32_FILE_BEGIN 0u
#define WIN32_FILE_END 2u
#define WIN32_ERROR_ALREADY_EXISTS 183u
#define WIN32_MOVE_REPLACE 0x1u

namespace os {

	struct win32_system_info {

		uint16_t architecture;
		uint16_t reserved;
		uint32_t page_size;
		void* least_address;
		void* most_address;
		uintptr_t active_mask;
		uint32_t processors;
		uint32_t processor_type;
		uint32_t granularity;
		uint16_t processor_level;
		uint16_t processor_revision;

	};

	struct win32_file_time {

		uint32_t low;
		uint32_t high;

	};

	struct win32_time_zone {

		int32_t bias;
		wchar_t standard_name [ 32 ];
		uint16_t standard_date [ 8 ];
		int32_t standard_bias;
		wchar_t daylight_name [ 32 ];
		uint16_t daylight_date [ 8 ];
		int32_t daylight_bias;

	};

	struct win32_find_data {

		uint32_t attributes;
		win32_file_time created;
		win32_file_time read;
		win32_file_time written;
		uint32_t size_high;
		uint32_t size_low;
		uint32_t reserved_one;
		uint32_t reserved_two;
		wchar_t name [ 260 ];
		wchar_t short_name [ 14 ];

	};

	struct win32_file_facts {

		uint32_t attributes;
		win32_file_time created;
		win32_file_time read;
		win32_file_time written;
		uint32_t size_high;
		uint32_t size_low;

	};

	struct win32_lock {

		void* state;

	};

	struct win32_signal {

		void* state;

	};

	typedef uint32_t ( __stdcall *win32_thread_entry ) ( void* given );

}

extern "C" {

	__declspec ( dllimport ) void* __stdcall GetStdHandle ( uint32_t which );

	__declspec ( dllimport ) int32_t __stdcall WriteFile ( void* file, const void* data, uint32_t size, uint32_t* written, void* overlapped );

	__declspec ( dllimport ) int32_t __stdcall PeekNamedPipe ( void* pipe, void* data, uint32_t size, uint32_t* read, uint32_t* waiting, uint32_t* left );

	__declspec ( dllimport ) uint32_t __stdcall GetFileType ( void* file );

	__declspec ( dllimport ) int32_t __stdcall ReadFile ( void* file, void* data, uint32_t size, uint32_t* read, void* overlapped );

	__declspec ( dllimport ) int32_t __stdcall SetConsoleOutputCP ( uint32_t code_page );

	__declspec ( dllimport ) int32_t __stdcall AttachConsole ( uint32_t process );

	__declspec ( dllimport ) int32_t __stdcall SetConsoleCtrlHandler ( int32_t ( __stdcall *heard ) ( uint32_t kind ), int32_t adding );

	__declspec ( dllimport ) int32_t __stdcall SetStdHandle ( uint32_t which, void* handle );

	__declspec ( dllimport ) __declspec ( noreturn ) void __stdcall ExitProcess ( uint32_t code );

	__declspec ( dllimport ) void* __stdcall VirtualAlloc ( void* at, size_t size, uint32_t kind, uint32_t protection );

	__declspec ( dllimport ) int32_t __stdcall VirtualFree ( void* at, size_t size, uint32_t kind );

	__declspec ( dllimport ) wchar_t* __stdcall GetCommandLineW ( );

	__declspec ( dllimport ) int32_t __stdcall QueryPerformanceCounter ( int64_t* count );

	__declspec ( dllimport ) int32_t __stdcall QueryPerformanceFrequency ( int64_t* frequency );

	__declspec ( dllimport ) void __stdcall GetSystemInfo ( os::win32_system_info* info );

	__declspec ( dllimport ) void __stdcall GetSystemTimePreciseAsFileTime ( os::win32_file_time* time );

	__declspec ( dllimport ) uint32_t __stdcall GetTimeZoneInformation ( os::win32_time_zone* zone );

	__declspec ( dllimport ) void __stdcall Sleep ( uint32_t milliseconds );

	__declspec ( dllimport ) void* __stdcall CreateWaitableTimerExW ( void* security, const wchar_t* name, uint32_t flags, uint32_t access );

	__declspec ( dllimport ) int32_t __stdcall SetWaitableTimer ( void* timer, const int64_t* due, int32_t period, void* routine, void* given, int32_t resume );

	__declspec ( dllimport ) uint32_t __stdcall GetLastError ( );

	__declspec ( dllimport ) void* __stdcall CreateFileW ( const wchar_t* path, uint32_t access, uint32_t share, void* security, uint32_t creation, uint32_t flags, void* pattern );

	__declspec ( dllimport ) int32_t __stdcall CloseHandle ( void* handle );

	__declspec ( dllimport ) int32_t __stdcall SetHandleInformation ( void* handle, uint32_t mask, uint32_t flags );

	__declspec ( dllimport ) int32_t __stdcall GetFileSizeEx ( void* file, int64_t* size );

	__declspec ( dllimport ) int32_t __stdcall SetFilePointerEx ( void* file, int64_t distance, int64_t* now, uint32_t from );

	__declspec ( dllimport ) int32_t __stdcall SetEndOfFile ( void* file );

	__declspec ( dllimport ) int32_t __stdcall FlushFileBuffers ( void* file );

	__declspec ( dllimport ) int32_t __stdcall DeleteFileW ( const wchar_t* path );

	__declspec ( dllimport ) int32_t __stdcall MoveFileExW ( const wchar_t* from, const wchar_t* to, uint32_t flags );

	__declspec ( dllimport ) int32_t __stdcall CreateDirectoryW ( const wchar_t* path, void* security );

	__declspec ( dllimport ) int32_t __stdcall RemoveDirectoryW ( const wchar_t* path );

	__declspec ( dllimport ) uint32_t __stdcall GetFileAttributesW ( const wchar_t* path );

	__declspec ( dllimport ) int32_t __stdcall GetFileAttributesExW ( const wchar_t* path, int32_t level, os::win32_file_facts* facts );

	__declspec ( dllimport ) int32_t __stdcall GetFileTime ( void* file, os::win32_file_time* created, os::win32_file_time* read, os::win32_file_time* written );

	__declspec ( dllimport ) int32_t __stdcall SetFileTime ( void* file, const os::win32_file_time* created, const os::win32_file_time* read, const os::win32_file_time* written );

	__declspec ( dllimport ) void* __stdcall FindFirstFileW ( const wchar_t* pattern, os::win32_find_data* found );

	__declspec ( dllimport ) int32_t __stdcall FindNextFileW ( void* search, os::win32_find_data* found );

	__declspec ( dllimport ) int32_t __stdcall FindClose ( void* search );

	__declspec ( dllimport ) uint32_t __stdcall GetCurrentDirectoryW ( uint32_t room, wchar_t* path );

	__declspec ( dllimport ) uint32_t __stdcall GetTempPathW ( uint32_t room, wchar_t* path );

	__declspec ( dllimport ) uint32_t __stdcall GetModuleFileNameW ( void* module, wchar_t* path, uint32_t room );

	__declspec ( dllimport ) uint32_t __stdcall GetCurrentProcessId ( );

	__declspec ( dllimport ) void* __stdcall CreateThread ( void* security, size_t stack, os::win32_thread_entry entry, void* given, uint32_t flags, uint32_t* id );

	__declspec ( dllimport ) uint32_t __stdcall WaitForSingleObject ( void* handle, uint32_t milliseconds );

	__declspec ( dllimport ) uint32_t __stdcall GetCurrentThreadId ( );

	__declspec ( dllimport ) int32_t __stdcall SwitchToThread ( );

	__declspec ( dllimport ) void __stdcall AcquireSRWLockExclusive ( os::win32_lock* lock );

	__declspec ( dllimport ) void __stdcall ReleaseSRWLockExclusive ( os::win32_lock* lock );

	__declspec ( dllimport ) int32_t __stdcall SleepConditionVariableSRW ( os::win32_signal* signal, os::win32_lock* lock, uint32_t milliseconds, uint32_t flags );

	__declspec ( dllimport ) void __stdcall WakeConditionVariable ( os::win32_signal* signal );

	__declspec ( dllimport ) void __stdcall WakeAllConditionVariable ( os::win32_signal* signal );

	__declspec ( dllimport ) void* __stdcall LoadLibraryW ( const wchar_t* name );

	__declspec ( dllimport ) void* __stdcall LoadLibraryExW ( const wchar_t* name, void* file, uint32_t flags );

	__declspec ( dllimport ) void* __stdcall GetProcAddress ( void* library, const char* symbol );

	__declspec ( dllimport ) int32_t __stdcall FreeLibrary ( void* library );

	__declspec ( dllimport ) void* __stdcall CreateMutexW ( void* security, int32_t owned, const wchar_t* name );

	__declspec ( dllimport ) int32_t __stdcall ReleaseMutex ( void* mutex );

	__declspec ( dllimport ) uint32_t __stdcall GetEnvironmentVariableW ( const wchar_t* name, wchar_t* value, uint32_t room );

	__declspec ( dllimport ) int32_t __stdcall SetEnvironmentVariableW ( const wchar_t* name, const wchar_t* value );

}

#endif