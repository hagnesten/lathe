#include "host/machine_lock/machine_lock.h"
#include "host/win32/win32.h"
#include "base/utf/utf.h"
#include "base/writer/writer.h"

void* host::machine_lock ( const char* name, int64_t wait_nanoseconds ) {

	base::writer full;
	base::list < wchar_t > wide;

	full.add ( "Local\\" ).add ( name );
	base::widen ( full.get ( ), full.size ( ), wide );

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

void host::machine_unlock ( void* lock ) {

	if ( !lock )
		return;

	ReleaseMutex ( lock );
	CloseHandle ( lock );

}