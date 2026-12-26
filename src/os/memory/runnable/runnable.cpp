#include "os/memory/runnable/runnable.h"
#include "os/memory/pages/pages.h"
#include "os/windows/kernel/kernel.h"
#include "os/windows/files/files.h"
#include "os/windows/runnable/runnable.h"
#include "os/linux/kernel/kernel.h"

void* os::runnable_take ( int64_t size ) {

	if ( size <= 0 )
		return nullptr;

	return pages_take ( size );

}

void os::runnable_give ( void* at, int64_t size ) {

	pages_give ( at, size );

}

#if defined ( _WIN32 )

bool os::runnable_seal ( void* at, int64_t size ) {

	uint32_t old = 0;

	if ( !at || VirtualProtect ( at, static_cast < size_t > ( size ), WIN32_PAGE_EXECUTE_READ, &old ) == 0 )
		return false;

	FlushInstructionCache ( GetCurrentProcess ( ), at, static_cast < size_t > ( size ) );

	return true;

}

#elif defined ( __linux__ )

bool os::runnable_seal ( void* at, int64_t size ) {

#if defined ( __aarch64__ )

	uint64_t kinds = 0;

	__asm__ ( "mrs %0, ctr_el0" : "=r" ( kinds ) );

	int64_t data = 4ll << ( kinds >> 16 & 15 );
	int64_t code = 4ll << ( kinds & 15 );
	uint8_t* first = static_cast < uint8_t* > ( at );

	for ( int64_t i = 0; at && i < size; i += data )
		__asm__ volatile ( "dc cvau, %0" : : "r" ( first + i ) : "memory" );

	__asm__ volatile ( "dsb ish" : : : "memory" );

	for ( int64_t i = 0; at && i < size; i += code )
		__asm__ volatile ( "ic ivau, %0" : : "r" ( first + i ) : "memory" );

	__asm__ volatile ( "dsb ish\n\tisb" : : : "memory" );

#endif

	return at && !linux_failed ( linux_call ( LINUX_CALL_MPROTECT, at, size, LINUX_PROT_READ | LINUX_PROT_EXEC ) );

}

#endif