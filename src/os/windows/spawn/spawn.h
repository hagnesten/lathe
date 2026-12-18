#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/windows/kernel/kernel.h"

#if defined ( _WIN32 )

#define WIN32_PIPE_ACCESS_INBOUND 0x1u
#define WIN32_PIPE_ACCESS_OUTBOUND 0x2u
#define WIN32_FLAG_OVERLAPPED 0x40000000u
#define WIN32_FLAG_FIRST_PIPE_INSTANCE 0x00080000u
#define WIN32_PIPE_BYTES 0x0u
#define WIN32_PIPE_REJECT_REMOTE 0x8u
#define WIN32_CREATE_SUSPENDED 0x4u
#define WIN32_CREATE_UNICODE_ENVIRONMENT 0x400u
#define WIN32_CREATE_NO_WINDOW 0x08000000u
#define WIN32_EXTENDED_STARTUP_INFO 0x00080000u
#define WIN32_START_SHOW_WINDOW 0x1u
#define WIN32_START_STD_HANDLES 0x100u
#define WIN32_SHOW_HIDE 0
#define WIN32_ATTRIBUTE_HANDLE_LIST 0x00020002u
#define WIN32_ERROR_IO_PENDING 997u
#define WIN32_JOB_EXTENDED_LIMITS 9
#define WIN32_JOB_COMPLETION_PORT 7
#define WIN32_JOB_KILL_ON_CLOSE 0x2000u
#define WIN32_JOB_MESSAGE_EXIT 7u
#define WIN32_JOB_MESSAGE_ABNORMAL_EXIT 8u
#define WIN32_PROCESS_TERMINATE 0x1u
#define WIN32_PROCESS_QUERY_LIMITED 0x1000u
#define WIN32_SYNCHRONIZE 0x00100000u
#define WIN32_STILL_ACTIVE 259u
#define SPAWN_KEY_PIPE 1u
#define SPAWN_KEY_JOB 2u
#define SPAWN_BUFFER_SIZE 65536
#define SPAWN_PIPES 3
#define SPAWN_BATCH 32

namespace os {

	struct spawn_hub;

	struct spawn_run;

	struct win32_spawn_security {

		uint32_t length;
		void* descriptor;
		int32_t inherit;

	};

	struct win32_spawn_startup {

		uint32_t size;
		wchar_t* reserved;
		wchar_t* desktop;
		wchar_t* title;
		uint32_t x;
		uint32_t y;
		uint32_t width;
		uint32_t height;
		uint32_t columns;
		uint32_t rows;
		uint32_t fill;
		uint32_t flags;
		uint16_t show;
		uint16_t reserved_size;
		uint8_t* reserved_bytes;
		void* input;
		void* output;
		void* error;
		void* attributes;

	};

	struct win32_spawn_information {

		void* process;
		void* thread;
		uint32_t process_id;
		uint32_t thread_id;

	};

	struct win32_spawn_overlapped {

		uintptr_t internal;
		uintptr_t internal_high;
		uint32_t offset;
		uint32_t offset_high;
		void* event;

	};

	struct win32_spawn_completion {

		uintptr_t key;
		win32_spawn_overlapped* overlapped;
		uintptr_t internal;
		uint32_t bytes;

	};

	struct win32_spawn_basic_limits {

		int64_t process_time;
		int64_t job_time;
		uint32_t flags;
		size_t least_working_set;
		size_t most_working_set;
		uint32_t active_processes;
		uintptr_t affinity;
		uint32_t priority_class;
		uint32_t scheduling_class;

	};

	struct win32_spawn_io_counters {

		uint64_t reads;
		uint64_t writes;
		uint64_t others;
		uint64_t read_bytes;
		uint64_t written_bytes;
		uint64_t other_bytes;

	};

	struct win32_spawn_limits {

		win32_spawn_basic_limits basic;
		win32_spawn_io_counters io;
		size_t process_memory;
		size_t job_memory;
		size_t most_process_memory;
		size_t most_job_memory;

	};

	struct win32_spawn_port_link {

		void* key;
		void* port;

	};

	struct spawn_pipe {

		win32_spawn_overlapped overlapped = { };
		spawn_run* owner = nullptr;
		void* handle = nullptr;
		bool pending = false;
		int32_t which = 0;
		char buffer [ SPAWN_BUFFER_SIZE ] = { };

	};

	struct spawn_run {

		spawn_pipe pipes [ SPAWN_PIPES ];
		spawn_hub* hub = nullptr;
		spawn_hub* own_hub = nullptr;
		void* process = nullptr;
		uint32_t id = 0;
		bool finished = false;
		bool killed = false;
		int32_t code = 0;
		stock::text input;
		stock::list < char > output;
		stock::list < char > error;

	};

}

extern "C" {

	__declspec ( dllimport ) void* __stdcall CreateNamedPipeW ( const wchar_t* name, uint32_t open_mode, uint32_t pipe_mode, uint32_t instances, uint32_t out_size, uint32_t in_size, uint32_t timeout, os::win32_spawn_security* security );

	__declspec ( dllimport ) int32_t __stdcall CreateProcessW ( const wchar_t* program, wchar_t* command, void* process_security, void* thread_security, int32_t inherit, uint32_t flags, void* environment, const wchar_t* folder, os::win32_spawn_startup* startup, os::win32_spawn_information* information );

	__declspec ( dllimport ) int32_t __stdcall InitializeProcThreadAttributeList ( void* list, uint32_t count, uint32_t flags, size_t* size );

	__declspec ( dllimport ) int32_t __stdcall UpdateProcThreadAttribute ( void* list, uint32_t flags, uintptr_t attribute, void* value, size_t size, void* previous, size_t* returned );

	__declspec ( dllimport ) void __stdcall DeleteProcThreadAttributeList ( void* list );

	__declspec ( dllimport ) void* __stdcall CreateIoCompletionPort ( void* file, void* port, uintptr_t key, uint32_t threads );

	__declspec ( dllimport ) int32_t __stdcall GetQueuedCompletionStatusEx ( void* port, os::win32_spawn_completion* entries, uint32_t count, uint32_t* removed, uint32_t milliseconds, int32_t alertable );

	__declspec ( dllimport ) int32_t __stdcall CancelIoEx ( void* file, void* overlapped );

	__declspec ( dllimport ) void* __stdcall CreateJobObjectW ( void* security, const wchar_t* name );

	__declspec ( dllimport ) int32_t __stdcall SetInformationJobObject ( void* job, int32_t kind, void* information, uint32_t size );

	__declspec ( dllimport ) int32_t __stdcall AssignProcessToJobObject ( void* job, void* process );

	__declspec ( dllimport ) uint32_t __stdcall ResumeThread ( void* thread );

	__declspec ( dllimport ) int32_t __stdcall TerminateProcess ( void* process, uint32_t code );

	__declspec ( dllimport ) int32_t __stdcall GetExitCodeProcess ( void* process, uint32_t* code );

	__declspec ( dllimport ) void* __stdcall OpenProcess ( uint32_t access, int32_t inherit, uint32_t id );

	__declspec ( dllimport ) wchar_t* __stdcall GetEnvironmentStringsW ( );

	__declspec ( dllimport ) int32_t __stdcall FreeEnvironmentStringsW ( wchar_t* block );

}

#endif