#include "os/process/machine_lock/machine_lock.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"
#include "os/time/clock/clock.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

#if defined ( _WIN32 )

void* os::machine_lock ( const char* name, int64_t wait_nanoseconds ) {

	stock::writer full;
	stock::list < wchar_t > wide;

	full.add ( "Local\\" ).add ( name );
	stock::widen ( full.get ( ), full.size ( ), wide );

	void* mutex = CreateMutexW ( nullptr, 0, wide.data ( ) );

	if ( !mutex )
		return nullptr;

	uint32_t wait = wait_nanoseconds < 0 ? WIN32_INFINITE : static_cast < uint32_t > ( wait_nanoseconds / 1000000 );
	uint32_t result = WaitForSingleObject ( mutex, wait );

	if ( result != WIN32_WAIT_TAKEN && result != WIN32_WAIT_ABANDONED ) {

		CloseHandle ( mutex );

		return nullptr;

	}

	return mutex;

}

void os::machine_unlock ( void* lock ) {

	if ( !lock )
		return;

	ReleaseMutex ( lock );
	CloseHandle ( lock );

}

#elif defined ( __linux__ )

void* os::machine_lock ( const char* name, int64_t wait_nanoseconds ) {

	linux_local_address address;
	stock::writer full;

	full.add ( "lathe-lock-" ).add ( name );

	int32_t length = stock::min ( full.size ( ), LINUX_LOCAL_PATH_ROOM - 1 );
	int64_t deadline = wait_nanoseconds < 0 ? -1 : clock_now ( ) + wait_nanoseconds;

	for ( int32_t i = 0; i < length; i++ )
		address.path [ i + 1 ] = full.get ( ) [ i ];

	for ( ;; ) {

		int64_t socket = linux_call ( LINUX_CALL_SOCKET, LINUX_AF_UNIX, LINUX_SOCK_STREAM | LINUX_SOCK_CLOEXEC, 0 );

		if ( linux_failed ( socket ) )
			return nullptr;

		int64_t bound = linux_call ( LINUX_CALL_BIND, socket, &address, static_cast < int64_t > ( sizeof ( uint16_t ) ) + 1 + length );

		if ( !linux_failed ( bound ) )
			return linux_handle ( static_cast < int32_t > ( socket ) );

		linux_call ( LINUX_CALL_CLOSE, socket );

		if ( bound != -LINUX_EADDRINUSE || ( deadline >= 0 && clock_now ( ) >= deadline ) )
			return nullptr;

		clock_rest ( 1000000 );

	}

}

void os::machine_unlock ( void* lock ) {

	if ( lock )
		linux_call ( LINUX_CALL_CLOSE, linux_file_of ( lock ) );

}

#endif