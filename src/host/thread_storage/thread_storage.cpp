#include "host/thread_storage/thread_storage.h"
#include "host/win32_threads/win32_threads.h"

#pragma comment ( linker, "/include:_tls_used" )
#pragma section ( ".tls", read, write )
#pragma section ( ".tls$ZZZ", read, write )
#pragma section ( ".rdata$T", read )

uint32_t _tls_index = 0;

__declspec ( allocate ( ".tls" ) ) char _tls_start = 0;

__declspec ( allocate ( ".tls$ZZZ" ) ) char _tls_end = 0;

constinit const host::thread_storage_call host::thread_storage_callbacks [ 2 ] = { host::thread_storage_callback, nullptr };

__declspec ( allocate ( ".rdata$T" ) ) constinit const host::win32_tls_directory _tls_used = { &_tls_start, &_tls_end, &_tls_index, host::thread_storage_callbacks, 0, 0 };

constinit thread_local host::thread_block host::thread_block_here;

constinit host::thread_storage_state host::thread_storage_now;

host::thread_block& host::thread_block_now ( ) {

	return thread_block_here;

}

bool host::thread_end_hook_add ( thread_end_hook hook ) {

	base::spin_hold hold ( thread_storage_now.lock );

	for ( int32_t i = 0; i < thread_storage_now.hook_count; i++ )
		if ( thread_storage_now.hooks [ i ] == hook )
			return true;

	if ( thread_storage_now.hook_count == THREAD_STORAGE_HOOK_MOST )
		return false;

	thread_storage_now.hooks [ thread_storage_now.hook_count++ ] = hook;

	return true;

}

void host::thread_end_hook_remove ( thread_end_hook hook ) {

	base::spin_hold hold ( thread_storage_now.lock );
	int32_t kept = 0;

	for ( int32_t i = 0; i < thread_storage_now.hook_count; i++ )
		if ( thread_storage_now.hooks [ i ] != hook )
			thread_storage_now.hooks [ kept++ ] = thread_storage_now.hooks [ i ];

	thread_storage_now.hook_count = kept;

}

void host::thread_storage_ended ( ) {

	thread_block& block = thread_block_now ( );
	thread_end_hook hooks [ THREAD_STORAGE_HOOK_MOST ];
	int32_t count = 0;

	if ( block.ending )
		return;

	block.ending = true;
	thread_storage_now.lock.lock ( );
	count = thread_storage_now.hook_count;

	for ( int32_t i = 0; i < count; i++ )
		hooks [ i ] = thread_storage_now.hooks [ i ];

	thread_storage_now.lock.unlock ( );

	for ( int32_t i = count - 1; i >= 0; i-- )
		hooks [ i ] ( block );

}

void host::thread_storage_callback ( void* module, uint32_t reason, void* reserved ) {

	if ( reason == WIN32_TLS_THREAD_DETACH )
		thread_storage_ended ( );

}