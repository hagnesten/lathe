#include "os/process/control/control.h"
#include "os/windows/kernel/kernel.h"
#include "stock/strings/utf/utf.h"

void os::process_exit ( int32_t code ) {

	ExitProcess ( static_cast < uint32_t > ( code ) );

}

int32_t os::processor_count ( ) {

	win32_system_info info = { };

	GetSystemInfo ( &info );

	return info.processors > 0 ? static_cast < int32_t > ( info.processors ) : 1;

}

uint32_t os::process_id ( ) {

	return GetCurrentProcessId ( );

}

const wchar_t* os::process_command_line ( ) {

	return GetCommandLineW ( );

}

stock::text os::process_path ( ) {

	wchar_t path [ 32768 ];
	uint32_t size = GetModuleFileNameW ( nullptr, path, 32768 );
	stock::text made = size > 0 && size < 32768 ? stock::narrow ( path, static_cast < int32_t > ( size ) ) : stock::text ( );

	for ( int32_t i = 0; i < made.used; i++ )
		if ( made.letters [ i ] == '\\' )
			made.letters [ i ] = '/';

	return made;

}

stock::text os::process_folder ( ) {

	wchar_t path [ 32768 ];
	uint32_t size = GetCurrentDirectoryW ( 32768, path );
	stock::text made = size > 0 && size < 32768 ? stock::narrow ( path, static_cast < int32_t > ( size ) ) : stock::text ( );

	for ( int32_t i = 0; i < made.used; i++ )
		if ( made.letters [ i ] == '\\' )
			made.letters [ i ] = '/';

	return made;

}