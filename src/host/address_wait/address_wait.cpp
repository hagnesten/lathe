#include "host/address_wait/address_wait.h"
#include "host/threads/threads.h"
#include "host/win32_threads/win32_threads.h"

bool host::address_wait ( const base::atomic < uint32_t >& word, uint32_t expected, int64_t nanoseconds ) {

	return WaitOnAddress ( &word.held, &expected, sizeof ( uint32_t ), thread_wait_span ( nanoseconds ) ) != 0;

}

void host::address_wake_one ( const base::atomic < uint32_t >& word ) {

	WakeByAddressSingle ( const_cast < uint32_t* > ( &word.held ) );

}

void host::address_wake_all ( const base::atomic < uint32_t >& word ) {

	WakeByAddressAll ( const_cast < uint32_t* > ( &word.held ) );

}