#include "os/process/control/control.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"

#if defined ( _WIN32 )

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

#elif defined ( __linux__ )

void os::process_exit ( int32_t code ) {

	for ( ;; )
		linux_call ( LINUX_CALL_EXIT_GROUP, code );

}

int32_t os::processor_count ( ) {

	uint64_t mask [ 16 ] = { };
	int64_t got = linux_call ( LINUX_CALL_SCHED_GETAFFINITY, 0, sizeof ( mask ), mask );
	int32_t count = 0;

	if ( linux_failed ( got ) )
		return 1;

	for ( int64_t i = 0; i < got / 8 && i < 16; i++ )
		count += __builtin_popcountll ( mask [ i ] );

	return count > 0 ? count : 1;

}

uint32_t os::process_id ( ) {

	return static_cast < uint32_t > ( linux_call ( LINUX_CALL_GETPID ) );

}

const wchar_t* os::process_command_line ( ) {

	return nullptr;

}

#endif