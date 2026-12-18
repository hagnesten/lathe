#include "host/pages/pages.h"
#include "host/win32/win32.h"

int64_t host::page_size ( ) {

	return 4096;

}

void* host::pages_take ( int64_t size ) {

	return VirtualAlloc ( nullptr, static_cast < size_t > ( size ), WIN32_MEM_RESERVE | WIN32_MEM_COMMIT, WIN32_PAGE_READWRITE );

}

void host::pages_give ( void* at, int64_t size ) {

	if ( at )
		VirtualFree ( at, 0, WIN32_MEM_RELEASE );

}

void* host::pages_reserve ( int64_t size ) {

	return VirtualAlloc ( nullptr, static_cast < size_t > ( size ), WIN32_MEM_RESERVE, WIN32_PAGE_NOACCESS );

}

bool host::pages_commit ( void* at, int64_t size ) {

	return VirtualAlloc ( at, static_cast < size_t > ( size ), WIN32_MEM_COMMIT, WIN32_PAGE_READWRITE ) != nullptr;

}

void host::pages_drop ( void* at, int64_t size ) {

	VirtualFree ( at, static_cast < size_t > ( size ), WIN32_MEM_DECOMMIT );

}