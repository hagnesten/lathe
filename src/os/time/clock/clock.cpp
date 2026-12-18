#include "os/time/clock/clock.h"
#include "os/windows/kernel/kernel.h"

int64_t os::clock_now ( ) {

	int64_t count = 0;
	int64_t rate = 1;

	QueryPerformanceCounter ( &count );
	QueryPerformanceFrequency ( &rate );

	return ( count / rate ) * 1000000000ll + ( count % rate ) * 1000000000ll / rate;

}

int64_t os::calendar_now ( ) {

	win32_file_time stamp = { 0, 0 };

	GetSystemTimePreciseAsFileTime ( &stamp );

	int64_t ticks = static_cast < int64_t > ( ( static_cast < uint64_t > ( stamp.high ) << 32 ) | stamp.low );

	return ( ticks - 116444736000000000ll ) * 100;

}

void os::clock_rest ( int64_t nanoseconds ) {

	if ( nanoseconds <= 0 ) {

		SwitchToThread ( );

		return;

	}

	Sleep ( static_cast < uint32_t > ( ( nanoseconds + 999999 ) / 1000000 ) );

}