#include "os/process/library/library.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"
#include "os/linux/elf/elf.h"
#include "stock/strings/utf/utf.h"

#if defined ( _WIN32 )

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

const char* os::library_name ( known_library which ) {

	return "vulkan-1.dll";

}

bool os::library_support ( ) {

	return true;

}

#elif defined ( __linux__ )

void* os::library_open ( const char* name ) {

	if ( !name || !name [ 0 ] )
		return nullptr;

	for ( elf_link_map* each = elf_loaded_list ( ); each; each = each->next ) {

		const char* path = each->name;
		const char* last = path;

		if ( !path || !path [ 0 ] )
			continue;

		for ( const char* at = path; *at; at++ )
			if ( *at == '/' )
				last = at + 1;

		if ( elf_name_same ( last, name ) || elf_name_same ( path, name ) )
			return each;

	}

	return nullptr;

}

void* os::library_find ( void* library, const char* symbol ) {

	elf_symbols table;
	elf_link_map* map = static_cast < elf_link_map* > ( library );

	if ( !map || !symbol || !elf_mapped_symbols ( map->base, map->dynamic, table ) )
		return nullptr;

	return elf_symbol_address ( table, symbol );

}

void os::library_close ( void* library ) {

}

const char* os::library_name ( known_library which ) {

	return "libvulkan.so.1";

}

bool os::library_support ( ) {

	return linux_process_now.hosted;

}

#endif