#include "os/process/library/library.h"
#include "os/windows/kernel/kernel.h"
#include "stock/strings/utf/utf.h"

void* os::library_open ( const char* name ) {

	stock::list < wchar_t > wide;

	stock::widen ( name, stock::length ( name ), wide );

	return LoadLibraryW ( wide.data ( ) );

}

void* os::library_find ( void* library, const char* symbol ) {

	return library ? GetProcAddress ( library, symbol ) : nullptr;

}

void os::library_close ( void* library ) {

	if ( library )
		FreeLibrary ( library );

}