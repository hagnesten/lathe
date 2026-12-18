#include "os/threading/address_wait/address_wait.h"
#include "os/threading/threads/threads.h"
#include "os/windows/threads/threads.h"
#include "os/linux/threads/threads.h"

#if defined ( _WIN32 )

bool os::address_wait ( const stock::atomic < uint32_t >& word, uint32_t expected, int64_t nanoseconds ) {

	return WaitOnAddress ( &word.held, &expected, sizeof ( uint32_t ), thread_wait_span ( nanoseconds ) ) != 0;

}

void os::address_wake_one ( const stock::atomic < uint32_t >& word ) {

	WakeByAddressSingle ( const_cast < uint32_t* > ( &word.held ) );

}

void os::address_wake_all ( const stock::atomic < uint32_t >& word ) {

	WakeByAddressAll ( const_cast < uint32_t* > ( &word.held ) );

}

#elif defined ( __linux__ )

bool os::address_wait ( const stock::atomic < uint32_t >& word, uint32_t expected, int64_t nanoseconds ) {

	return linux_futex_wait ( &word.held, expected, nanoseconds );

}

void os::address_wake_one ( const stock::atomic < uint32_t >& word ) {

	linux_futex_wake ( &word.held, 1 );

}

void os::address_wake_all ( const stock::atomic < uint32_t >& word ) {

	linux_futex_wake ( &word.held, LINUX_FUTEX_EVERYONE );

}

#endif