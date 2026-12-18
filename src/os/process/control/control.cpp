#include "os/process/control/control.h"
#include "os/windows/kernel/kernel.h"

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