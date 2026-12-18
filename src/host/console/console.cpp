#include "host/console/console.h"
#include "host/win32/win32.h"

void host::console_begin ( ) {

	SetConsoleOutputCP ( WIN32_CODE_PAGE_UTF8 );

}

void host::console_write ( const char* text, int64_t size ) {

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

void host::console_error ( const char* text, int64_t size ) {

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