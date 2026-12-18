#include "os/memory/runnable/runnable.h"
#include "os/memory/pages/pages.h"
#include "os/windows/kernel/kernel.h"
#include "os/windows/files/files.h"
#include "os/windows/runnable/runnable.h"

void* os::runnable_take ( int64_t size ) {

	if ( size <= 0 )
		return nullptr;

	return pages_take ( size );

}

bool os::runnable_seal ( void* at, int64_t size ) {

	uint32_t old = 0;

	if ( !at || VirtualProtect ( at, static_cast < size_t > ( size ), WIN32_PAGE_EXECUTE_READ, &old ) == 0 )
		return false;

	FlushInstructionCache ( GetCurrentProcess ( ), at, static_cast < size_t > ( size ) );

	return true;

}

void os::runnable_give ( void* at, int64_t size ) {

	pages_give ( at, size );

}