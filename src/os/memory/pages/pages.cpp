#include "os/memory/pages/pages.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"

#if defined ( _WIN32 )

int64_t os::page_size ( ) {

	return 4096;

}

void* os::pages_take ( int64_t size ) {

	return VirtualAlloc ( nullptr, static_cast < size_t > ( size ), WIN32_MEM_RESERVE | WIN32_MEM_COMMIT, WIN32_PAGE_READWRITE );

}

void os::pages_give ( void* at, int64_t size ) {

	if ( at )
		VirtualFree ( at, 0, WIN32_MEM_RELEASE );

}

void* os::pages_reserve ( int64_t size ) {

	return VirtualAlloc ( nullptr, static_cast < size_t > ( size ), WIN32_MEM_RESERVE, WIN32_PAGE_NOACCESS );

}

bool os::pages_commit ( void* at, int64_t size ) {

	return VirtualAlloc ( at, static_cast < size_t > ( size ), WIN32_MEM_COMMIT, WIN32_PAGE_READWRITE ) != nullptr;

}

void os::pages_drop ( void* at, int64_t size ) {

	VirtualFree ( at, static_cast < size_t > ( size ), WIN32_MEM_DECOMMIT );

}

#elif defined ( __linux__ )

int64_t os::page_size ( ) {

	return linux_process_now.page_size;

}

void* os::pages_take ( int64_t size ) {

	if ( size <= 0 )
		return nullptr;

	return linux_map ( nullptr, size, LINUX_PROT_READ | LINUX_PROT_WRITE, LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS, -1, 0 );

}

void os::pages_give ( void* at, int64_t size ) {

	if ( at && size > 0 )
		linux_call ( LINUX_CALL_MUNMAP, at, size );

}

void* os::pages_reserve ( int64_t size ) {

	if ( size <= 0 )
		return nullptr;

	return linux_map ( nullptr, size, LINUX_PROT_NONE, LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS | LINUX_MAP_NORESERVE, -1, 0 );

}

bool os::pages_commit ( void* at, int64_t size ) {

	return at && !linux_failed ( linux_call ( LINUX_CALL_MPROTECT, at, size, LINUX_PROT_READ | LINUX_PROT_WRITE ) );

}

void os::pages_drop ( void* at, int64_t size ) {

	if ( !at )
		return;

	linux_call ( LINUX_CALL_MADVISE, at, size, LINUX_MADV_DONTNEED );
	linux_call ( LINUX_CALL_MPROTECT, at, size, LINUX_PROT_NONE );

}

#endif