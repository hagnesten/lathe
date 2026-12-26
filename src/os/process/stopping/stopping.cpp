#include "os/process/stopping/stopping.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"

constinit stock::atomic < bool > os::stopping_now;

bool os::stopping_asked ( ) {

	return stopping_now.load ( );

}

#if defined ( _WIN32 )

extern "C" int32_t __stdcall stopping_heard ( uint32_t kind ) {

	os::stopping_now.store ( true );

	if ( kind >= WIN32_CONSOLE_CLOSE )
		Sleep ( STOPPING_WAIT );

	return 1;

}

void os::stopping_begin ( ) {

	SetConsoleCtrlHandler ( stopping_heard, 1 );

}

#elif defined ( __linux__ )

extern "C" void stopping_heard ( int32_t ) {

	os::stopping_now.store ( true );

}

extern "C" __attribute__ ( ( naked ) ) void stopping_return ( ) {

#if defined ( __aarch64__ )
	__asm__ volatile ( "mov x8, #139\n\tsvc #0" );
#else
	__asm__ volatile ( "movl $15, %eax\n\tsyscall" );
#endif

}

void os::stopping_begin ( ) {

	linux_signal_action heard;

	heard.handler = reinterpret_cast < uint64_t > ( stopping_heard );
	heard.flags = LINUX_SIGNAL_RESTART | LINUX_SIGNAL_RESTORER;
	heard.restorer = reinterpret_cast < uint64_t > ( stopping_return );
	linux_call ( LINUX_CALL_SIGNAL_ACTION, LINUX_SIGINT, &heard, nullptr, 8 );
	linux_call ( LINUX_CALL_SIGNAL_ACTION, LINUX_SIGTERM, &heard, nullptr, 8 );

}

#endif