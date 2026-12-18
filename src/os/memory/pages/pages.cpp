#include "os/memory/pages/pages.h"
#include "os/windows/kernel/kernel.h"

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