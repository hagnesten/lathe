#include "host/process/process.h"
#include "host/win32/win32.h"

void host::process_exit ( int32_t code ) {

	ExitProcess ( static_cast < uint32_t > ( code ) );

}

int32_t host::processor_count ( ) {

	win32_system_info info = { };

	GetSystemInfo ( &info );

	return info.processors > 0 ? static_cast < int32_t > ( info.processors ) : 1;

}

uint32_t host::process_id ( ) {

	return GetCurrentProcessId ( );

}

const wchar_t* host::process_command_line ( ) {

	return GetCommandLineW ( );

}