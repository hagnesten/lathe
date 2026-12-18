#include "os/process/console/console.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"

#if defined ( _WIN32 )

void os::console_begin ( ) {

	if ( !GetStdHandle ( WIN32_STD_OUTPUT ) && AttachConsole ( WIN32_PARENT_CONSOLE ) ) {

		void* shown = CreateFileW ( L"CONOUT$", WIN32_GENERIC_READ | WIN32_GENERIC_WRITE, WIN32_SHARE_READ | WIN32_SHARE_WRITE, nullptr, WIN32_OPEN_EXISTING, 0, nullptr );

		if ( shown && shown != reinterpret_cast < void* > ( -1ll ) ) {

			SetStdHandle ( WIN32_STD_OUTPUT, shown );
			SetStdHandle ( WIN32_STD_ERROR, shown );

		}

	}

	SetConsoleOutputCP ( WIN32_CODE_PAGE_UTF8 );

}

void os::console_write ( const char* text, int64_t size ) {

	void* out = GetStdHandle ( WIN32_STD_OUTPUT );

	while ( out && size > 0 ) {

		uint32_t part = size > 0x40000000 ? 0x40000000u : static_cast < uint32_t > ( size );
		uint32_t written = 0;

		if ( !WriteFile ( out, text, part, &written, nullptr ) || written == 0 )
			return;

		text += written;
		size -= written;

	}

}

int64_t os::console_read ( char* into, int64_t room ) {

	void* in = GetStdHandle ( WIN32_STD_INPUT );
	uint32_t got = 0;

	if ( !in || room <= 0 )
		return 0;

	if ( !ReadFile ( in, into, room > 0x40000000 ? 0x40000000u : static_cast < uint32_t > ( room ), &got, nullptr ) )
		return 0;

	return got;

}

void os::console_error ( const char* text, int64_t size ) {

	void* out = GetStdHandle ( WIN32_STD_ERROR );

	while ( out && size > 0 ) {

		uint32_t part = size > 0x40000000 ? 0x40000000u : static_cast < uint32_t > ( size );
		uint32_t written = 0;

		if ( !WriteFile ( out, text, part, &written, nullptr ) || written == 0 )
			return;

		text += written;
		size -= written;

	}

}

#elif defined ( __linux__ )

void os::console_begin ( ) {

}

void os::console_write ( const char* text, int64_t size ) {

	linux_write_all ( LINUX_STDOUT, text, size );

}

int64_t os::console_read ( char* into, int64_t room ) {

	if ( room <= 0 )
		return 0;

	int64_t got = linux_call ( LINUX_CALL_READ, LINUX_STDIN, into, room > 0x40000000 ? 0x40000000ll : room );

	while ( got == -LINUX_EINTR )
		got = linux_call ( LINUX_CALL_READ, LINUX_STDIN, into, room > 0x40000000 ? 0x40000000ll : room );

	return got > 0 ? got : 0;

}

void os::console_error ( const char* text, int64_t size ) {

	linux_write_all ( LINUX_STDERR, text, size );

}

#endif