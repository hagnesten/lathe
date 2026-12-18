#include "os/random/entropy/entropy.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"

#if defined ( _WIN32 )

bool os::entropy_fill ( void* into, int64_t size ) {

	if ( !into || size < 0 )
		return false;

	if ( size == 0 )
		return true;

	void* library = LoadLibraryW ( L"bcryptprimitives.dll" );
	int32_t ( __stdcall* fill ) ( uint8_t*, uint64_t ) = library ? reinterpret_cast < int32_t ( __stdcall* ) ( uint8_t*, uint64_t ) > ( GetProcAddress ( library, "ProcessPrng" ) ) : nullptr;

	return fill && fill ( static_cast < uint8_t* > ( into ), static_cast < uint64_t > ( size ) ) != 0;

}

#elif defined ( __linux__ )

bool os::entropy_fill ( void* into, int64_t size ) {

	if ( !into || size < 0 )
		return false;

	uint8_t* at = static_cast < uint8_t* > ( into );
	int64_t left = size;

	while ( left > 0 ) {

		int64_t step = left < ENTROPY_STEP_MOST ? left : ENTROPY_STEP_MOST;
		int64_t got = linux_call ( ENTROPY_LINUX_CALL, at, step, 0 );

		if ( linux_failed ( got ) ) {

			if ( linux_error ( got ) == 4 )
				continue;

			return false;

		}

		at += got;
		left -= got;

	}

	return true;

}

#endif