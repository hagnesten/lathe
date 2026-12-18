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

void os::clock_rest_until ( int64_t deadline ) {

	int64_t left = deadline - clock_now ( );

	if ( left <= 0 )
		return;

	if ( left > CLOCK_SPIN ) {

		void* timer = CreateWaitableTimerExW ( nullptr, nullptr, CLOCK_TIMER_HIGH_RESOLUTION, CLOCK_TIMER_ACCESS );
		int64_t due = -( ( left - CLOCK_SPIN ) / 100 );

		if ( timer && due < 0 && SetWaitableTimer ( timer, &due, 0, nullptr, nullptr, 0 ) )
			WaitForSingleObject ( timer, CLOCK_FOREVER );
		else if ( !timer )
			Sleep ( static_cast < uint32_t > ( ( left - CLOCK_SPIN ) / 1000000 ) );

		if ( timer )
			CloseHandle ( timer );

	}

	while ( clock_now ( ) < deadline )
		SwitchToThread ( );

}