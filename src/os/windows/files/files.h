#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/windows/kernel/kernel.h"
#include "os/files/files/files.h"
#include "os/files/reading/reading.h"

#if defined ( _WIN32 )

#define WIN32_HANDLE_NONE ( reinterpret_cast < void* > ( static_cast < intptr_t > ( -1 ) ) )
#define WIN32_ERROR_FILE_NOT_FOUND 2u
#define WIN32_ERROR_PATH_NOT_FOUND 3u
#define WIN32_ERROR_ACCESS_DENIED 5u
#define WIN32_ERROR_INVALID_HANDLE 6u
#define WIN32_ERROR_NOT_ENOUGH_MEMORY 8u
#define WIN32_ERROR_OUT_OF_MEMORY 14u
#define WIN32_ERROR_INVALID_DRIVE 15u
#define WIN32_ERROR_NO_MORE_FILES 18u
#define WIN32_ERROR_WRITE_PROTECT 19u
#define WIN32_ERROR_NOT_READY 21u
#define WIN32_ERROR_SHARING_VIOLATION 32u
#define WIN32_ERROR_LOCK_VIOLATION 33u
#define WIN32_ERROR_HANDLE_EOF 38u
#define WIN32_ERROR_HANDLE_DISK_FULL 39u
#define WIN32_ERROR_BAD_NETPATH 53u
#define WIN32_ERROR_BAD_NET_NAME 67u
#define WIN32_ERROR_FILE_EXISTS 80u
#define WIN32_ERROR_INVALID_PARAMETER 87u
#define WIN32_ERROR_DISK_FULL 112u
#define WIN32_ERROR_INVALID_NAME 123u
#define WIN32_ERROR_DIR_NOT_EMPTY 145u
#define WIN32_ERROR_BAD_PATHNAME 161u
#define WIN32_ERROR_BUSY 170u
#define WIN32_ERROR_FILENAME_TOO_LONG 206u
#define WIN32_ERROR_DIRECTORY 267u
#define WIN32_ERROR_OPERATION_ABORTED 995u
#define WIN32_ERROR_IO_INCOMPLETE 996u
#define WIN32_ERROR_IO_PENDING 997u
#define WIN32_ERROR_FILE_INVALID 1006u
#define WIN32_ERROR_NOTIFY_ENUM_DIR 1022u
#define WIN32_ERROR_USER_MAPPED_FILE 1224u
#define WIN32_ERROR_DISK_QUOTA 1295u
#define WIN32_ERROR_PRIVILEGE_NOT_HELD 1314u
#define WIN32_ERROR_CANT_ACCESS_FILE 1920u
#define WIN32_CREATE_NEW 1u
#define WIN32_FILE_LIST_DIRECTORY 0x1u
#define WIN32_ATTRIBUTE_READONLY 0x1u
#define WIN32_ATTRIBUTE_REPARSE 0x400u
#define WIN32_FLAG_OVERLAPPED 0x40000000u
#define WIN32_FLAG_NO_BUFFERING 0x20000000u
#define WIN32_MOVE_COPY_ALLOWED 0x2u
#define WIN32_MOVE_WRITE_THROUGH 0x8u
#define WIN32_FILE_INFO_BASIC 0
#define WIN32_FILE_INFO_END_OF_FILE 6
#define WIN32_FIND_BASIC 1
#define WIN32_FIND_LARGE_FETCH 2u
#define WIN32_PAGE_READONLY 0x02u
#define WIN32_MAP_WRITE 0x2u
#define WIN32_MAP_READ 0x4u
#define WIN32_NOTIFY_FILE_NAME 0x1u
#define WIN32_NOTIFY_FOLDER_NAME 0x2u
#define WIN32_NOTIFY_SIZE 0x8u
#define WIN32_NOTIFY_LAST_WRITE 0x10u
#define WIN32_ACTION_ADDED 1u
#define WIN32_ACTION_REMOVED 2u
#define WIN32_ACTION_MODIFIED 3u
#define WIN32_ACTION_RENAMED_OLD 4u
#define WIN32_ACTION_RENAMED_NEW 5u
#define WIN32_STACK_IS_RESERVATION 0x00010000u
#define WIN32_TIME_UNIX_START 116444736000000000ll

namespace os {

	struct win32_overlapped {

		uintptr_t internal;
		uintptr_t internal_high;
		uint32_t offset;
		uint32_t offset_high;
		void* event;

	};

	struct win32_overlapped_entry {

		uintptr_t key;
		win32_overlapped* overlapped;
		uintptr_t internal;
		uint32_t transferred;

	};

	struct win32_notify {

		uint32_t next;
		uint32_t action;
		uint32_t name_bytes;
		wchar_t name [ 1 ];

	};

	struct win32_end_of_file {

		int64_t size;

	};

	struct win32_file_basics {

		int64_t created;
		int64_t read;
		int64_t written;
		int64_t changed;
		uint32_t attributes;

	};

	struct watch_state {

		void* folder = nullptr;
		void* event = nullptr;
		uint8_t* buffer = nullptr;
		win32_overlapped overlapped = { };
		stock::text renamed_from;
		bool reading = false;

	};

	file_error watch_arm ( watch_state& state );

	struct reading_slot {

		win32_overlapped overlapped = { };
		int32_t job = -1;
		uint32_t asked = 0;

	};

	struct reading_state {

		void* port = nullptr;
		stock::list < void* > files;
		stock::list < bool > uncached;
		stock::list < reading_slot > slots;
		stock::list < read_job > jobs;
		stock::list < int32_t > free_jobs;
		int64_t queued = 0;
		int64_t finished = 0;
		int32_t busy = 0;

	};

	file_error win32_error ( uint32_t code );

	file_error win32_failure ( const wchar_t* path, uint32_t code );

	void win32_move_on ( void* made, const wchar_t* onto );

	file_error win32_move_over ( const wchar_t* from, const wchar_t* onto, uint32_t how );

	bool win32_starts ( const wchar_t* letters, int32_t count, const wchar_t* head );

	int32_t win32_path_root ( const wchar_t* path, int32_t count );

	file_error win32_path ( const stock::text& path, stock::list < wchar_t >& out );

	stock::text win32_path_text ( const wchar_t* path, int32_t count );

	int64_t win32_time ( win32_file_time stamp );

}

extern "C" {

	__declspec ( dllimport ) uint32_t __stdcall GetFullPathNameW ( const wchar_t* path, uint32_t room, wchar_t* out, wchar_t** name );

	__declspec ( dllimport ) int32_t __stdcall GetFileInformationByHandleEx ( void* file, int32_t kind, void* facts, uint32_t size );

	__declspec ( dllimport ) int32_t __stdcall SetFileInformationByHandle ( void* file, int32_t kind, void* facts, uint32_t size );

	__declspec ( dllimport ) int32_t __stdcall CopyFileW ( const wchar_t* from, const wchar_t* to, int32_t keep_existing );

	__declspec ( dllimport ) void* __stdcall FindFirstFileExW ( const wchar_t* pattern, int32_t level, os::win32_find_data* found, int32_t search, void* filter, uint32_t flags );

	__declspec ( dllimport ) void* __stdcall CreateFileMappingW ( void* file, void* security, uint32_t protection, uint32_t size_high, uint32_t size_low, const wchar_t* name );

	__declspec ( dllimport ) void* __stdcall MapViewOfFile ( void* mapping, uint32_t access, uint32_t offset_high, uint32_t offset_low, size_t size );

	__declspec ( dllimport ) int32_t __stdcall UnmapViewOfFile ( const void* at );

	__declspec ( dllimport ) int32_t __stdcall FlushViewOfFile ( const void* at, size_t size );

	__declspec ( dllimport ) int32_t __stdcall ReadDirectoryChangesW ( void* folder, void* buffer, uint32_t size, int32_t subtree, uint32_t filter, uint32_t* returned, os::win32_overlapped* overlapped, void* routine );

	__declspec ( dllimport ) int32_t __stdcall GetOverlappedResult ( void* file, os::win32_overlapped* overlapped, uint32_t* transferred, int32_t wait );

	__declspec ( dllimport ) int32_t __stdcall CancelIoEx ( void* file, os::win32_overlapped* overlapped );

	__declspec ( dllimport ) void* __stdcall CreateEventW ( void* security, int32_t manual, int32_t signaled, const wchar_t* name );

	__declspec ( dllimport ) void* __stdcall CreateIoCompletionPort ( void* file, void* port, uintptr_t key, uint32_t threads );

	__declspec ( dllimport ) int32_t __stdcall GetQueuedCompletionStatusEx ( void* port, os::win32_overlapped_entry* entries, uint32_t room, uint32_t* taken, uint32_t milliseconds, int32_t alertable );

	__declspec ( dllimport ) int32_t __stdcall PostQueuedCompletionStatus ( void* port, uint32_t transferred, uintptr_t key, os::win32_overlapped* overlapped );

	__declspec ( dllimport ) uint32_t __stdcall GetEnvironmentVariableW ( const wchar_t* name, wchar_t* out, uint32_t room );

	__declspec ( dllimport ) void* __stdcall GetCurrentProcess ( );

	__declspec ( dllimport ) int32_t __stdcall GetProcessHandleCount ( void* process, uint32_t* count );

}

#endif