#include "host/library/library.h"
#include "host/win32/win32.h"
#include "base/utf/utf.h"

void* host::library_open ( const char* name ) {

	base::list < wchar_t > wide;

	base::widen ( name, base::length ( name ), wide );

	return LoadLibraryW ( wide.data ( ) );

}

void* host::library_find ( void* library, const char* symbol ) {

	return library ? GetProcAddress ( library, symbol ) : nullptr;

}

void host::library_close ( void* library ) {

	if ( library )
		FreeLibrary ( library );

}