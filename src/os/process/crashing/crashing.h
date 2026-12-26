#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"

#define CRASHING_PATH 1040
#define CRASHING_ABOUT 2048
#define CRASHING_LINES 64
#define CRASHING_LINE 256
#define CRASHING_TEXT 49152
#define CRASHING_FRAMES 48
#define CRASHING_DEEPEST 128
#define CRASHING_PAGE 4096
#define CRASHING_STACK 65536

namespace os {

	struct crash_page {

		stock::atomic < bool > on;
		stock::atomic < uint32_t > told;
		stock::atomic < uint32_t > line;
		stock::atomic < int64_t > tick;
		char path [ CRASHING_PATH ] = { };
		wchar_t wide [ CRASHING_PATH ] = { };
		char about [ CRASHING_ABOUT ] = { };
		char lines [ CRASHING_LINES ] [ CRASHING_LINE ] = { };
		char text [ CRASHING_TEXT ] = { };
		int32_t size = 0;
		uint64_t frames [ CRASHING_FRAMES ] = { };
		uint64_t words [ CRASHING_PAGE / 8 ] = { };
		alignas ( 16 ) uint8_t stack [ CRASHING_STACK ] = { };

	};

	extern crash_page crashing_page;

	bool crashing_begin ( const stock::text& path, const stock::text& about );

	void crashing_end ( );

	void crashing_tick ( int64_t tick );

	void crashing_say ( const stock::text& words );

	void crashing_copy ( char* to, int32_t room, const stock::text& from );

	void crashing_put ( const char* words );

	void crashing_put_number ( uint64_t value, uint32_t base );

	void crashing_put_place ( uint64_t at );

	bool crashing_inside ( uint64_t at );

	void crashing_report ( const char* kind, uint64_t at, uint64_t touched, bool touches, int32_t frames );

	bool crashing_watch ( const stock::text& path );

	void crashing_unwatch ( );

	uint64_t crashing_image ( uint64_t& size );

	void crashing_store ( );

}

#if defined ( _WIN32 )

#define WIN32_FAULT_ACCESS 0xC0000005u
#define WIN32_FAULT_STACK 0xC00000FDu
#define WIN32_FAULT_CODE 0xC000001Du
#define WIN32_FAULT_DIVIDE 0xC0000094u
#define WIN32_IMAGE_HEADER 0x3C
#define WIN32_IMAGE_SIZE 80

namespace os {

	struct win32_fault_record {

		uint32_t code;
		uint32_t flags;
		win32_fault_record* before;
		void* address;
		uint32_t count;
		uint64_t given [ 15 ];

	};

	struct win32_fault {

		win32_fault_record* record;
		void* context;

	};

	typedef int32_t ( __stdcall *win32_fault_heard ) ( win32_fault* fault );

}

extern "C" {

	__declspec ( dllimport ) void* __stdcall SetUnhandledExceptionFilter ( os::win32_fault_heard heard );

	__declspec ( dllimport ) int32_t __stdcall SetThreadStackGuarantee ( uint32_t* room );

	__declspec ( dllimport ) uint16_t __stdcall RtlCaptureStackBackTrace ( uint32_t skipped, uint32_t room, void** frames, uint32_t* sum );

}

#elif defined ( __linux__ )

#define LINUX_CALL_SIGNAL_STACK 131
#define LINUX_CALL_READ_PROCESS 310
#define LINUX_SIGILL 4
#define LINUX_SIGBUS 7
#define LINUX_SIGFPE 8
#define LINUX_SIGSEGV 11
#define LINUX_SIGNAL_FACTS 0x4
#define LINUX_SIGNAL_ASIDE 0x08000000
#define LINUX_SIGNAL_ONCE 0x80000000u
#define LINUX_FAULT_TOUCHED 16
#define LINUX_FAULT_STACK 160
#define LINUX_FAULT_PLACE 168

namespace os {

	struct linux_signal_stack {

		void* from = nullptr;
		int32_t flags = 0;
		int32_t spare = 0;
		uint64_t size = 0;

	};

	struct linux_piece {

		void* from = nullptr;
		uint64_t size = 0;

	};

}

#endif