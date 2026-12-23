#include "os/time/clock/clock.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"
#include "os/files/files/files.h"
#include "stock/essentials/endian/endian.h"

int64_t os::clock_zone_offset ( const uint8_t* bytes, int64_t size, int64_t seconds ) {

	if ( !bytes || size < CLOCK_ZONE_HEADER || bytes [ 0 ] != 'T' || bytes [ 1 ] != 'Z' || bytes [ 2 ] != 'i' || bytes [ 3 ] != 'f' )
		return 0;

	int64_t at = 0;
	int32_t wide = 4;

	for ( int32_t round = 0; round < 2; round++ ) {

		if ( at + CLOCK_ZONE_HEADER > size )
			return 0;

		const uint8_t* head = bytes + at;
		int64_t utc_count = stock::read_be32 ( head + 20 );
		int64_t standard_count = stock::read_be32 ( head + 24 );
		int64_t leap_count = stock::read_be32 ( head + 28 );
		int64_t times = stock::read_be32 ( head + 32 );
		int64_t types = stock::read_be32 ( head + 36 );
		int64_t letters = stock::read_be32 ( head + 40 );
		int64_t body = at + CLOCK_ZONE_HEADER;
		int64_t length = times * wide + times + types * 6 + letters + leap_count * ( wide + 4 ) + standard_count + utc_count;

		if ( types <= 0 || body + length > size )
			return 0;

		if ( round == 0 && head [ 4 ] >= '2' ) {

			at = body + length;
			wide = 8;

			continue;

		}

		const uint8_t* stamps = bytes + body;
		const uint8_t* indexes = stamps + times * wide;
		const uint8_t* infos = indexes + times;
		int64_t chosen = -1;

		for ( int64_t i = 0; i < times; i++ ) {

			int64_t when = wide == 8 ? static_cast < int64_t > ( stock::read_be64 ( stamps + i * 8 ) ) : static_cast < int64_t > ( static_cast < int32_t > ( stock::read_be32 ( stamps + i * 4 ) ) );

			if ( when <= seconds )
				chosen = indexes [ i ];

		}

		if ( chosen < 0 ) {

			chosen = 0;

			for ( int64_t t = 0; t < types; t++ ) {

				if ( infos [ t * 6 + 4 ] == 0 ) {

					chosen = t;

					break;

				}

			}

		}

		if ( chosen >= types )
			return 0;

		return static_cast < int32_t > ( stock::read_be32 ( infos + chosen * 6 ) );

	}

	return 0;

}

#if defined ( _WIN32 )

int64_t os::clock_now ( ) {

	int64_t count = 0;

	QueryPerformanceCounter ( &count );

	return clock_from_count ( count );

}

int64_t os::clock_from_count ( int64_t count ) {

	int64_t rate = 1;

	QueryPerformanceFrequency ( &rate );

	return ( count / rate ) * 1000000000ll + ( count % rate ) * 1000000000ll / rate;

}

int64_t os::calendar_now ( ) {

	win32_file_time stamp = { 0, 0 };

	GetSystemTimePreciseAsFileTime ( &stamp );

	int64_t ticks = static_cast < int64_t > ( ( static_cast < uint64_t > ( stamp.high ) << 32 ) | stamp.low );

	return ( ticks - 116444736000000000ll ) * 100;

}

int64_t os::calendar_offset ( ) {

	win32_time_zone zone = { };
	uint32_t kind = GetTimeZoneInformation ( &zone );

	if ( kind == CLOCK_ZONE_FAILED )
		return 0;

	int32_t minutes = zone.bias + ( kind == CLOCK_ZONE_DAYLIGHT ? zone.daylight_bias : kind == CLOCK_ZONE_STANDARD ? zone.standard_bias : 0 );

	return -static_cast < int64_t > ( minutes ) * 60ll * 1000000000ll;

}

void os::clock_rest ( int64_t nanoseconds ) {

	if ( nanoseconds <= 0 ) {

		SwitchToThread ( );

		return;

	}

	void* timer = CreateWaitableTimerExW ( nullptr, nullptr, CLOCK_TIMER_HIGH_RESOLUTION, CLOCK_TIMER_ACCESS );
	int64_t due = -( ( nanoseconds + 99 ) / 100 );

	if ( timer && SetWaitableTimer ( timer, &due, 0, nullptr, nullptr, 0 ) )
		WaitForSingleObject ( timer, CLOCK_FOREVER );
	else
		Sleep ( static_cast < uint32_t > ( ( nanoseconds + 999999 ) / 1000000 ) );

	if ( timer )
		CloseHandle ( timer );

}

void os::clock_rest_until ( int64_t deadline ) {

	int64_t left = deadline - clock_now ( );

	if ( left <= 0 )
		return;

	if ( left > CLOCK_SPIN )
		clock_rest ( left - CLOCK_SPIN );

	while ( clock_now ( ) < deadline )
		SwitchToThread ( );

}

#elif defined ( __linux__ )

int64_t os::linux_clock_read ( int32_t clock ) {

	linux_time now;

	if ( !linux_process_now.clock_read || linux_process_now.clock_read ( clock, &now ) != 0 )
		linux_call ( LINUX_CALL_CLOCK_GETTIME, clock, &now );

	return linux_nanoseconds ( now );

}

int64_t os::clock_now ( ) {

	return linux_clock_read ( LINUX_CLOCK_MONOTONIC );

}

int64_t os::calendar_now ( ) {

	return linux_clock_read ( LINUX_CLOCK_REALTIME );

}

int64_t os::calendar_offset ( ) {

	stock::list < uint8_t > bytes;

	if ( file_load ( stock::text ( "/etc/localtime" ), bytes ) != file_error::NONE )
		return 0;

	return clock_zone_offset ( bytes.data ( ), bytes.count ( ), calendar_now ( ) / 1000000000ll ) * 1000000000ll;

}

void os::clock_rest ( int64_t nanoseconds ) {

	if ( nanoseconds <= 0 ) {

		linux_call ( LINUX_CALL_SCHED_YIELD );

		return;

	}

	linux_time span = linux_span ( nanoseconds );
	int64_t result = linux_call ( LINUX_CALL_NANOSLEEP, &span, &span );

	while ( result == -LINUX_EINTR )
		result = linux_call ( LINUX_CALL_NANOSLEEP, &span, &span );

}

void os::clock_rest_until ( int64_t deadline ) {

	int64_t left = deadline - clock_now ( );

	if ( left <= 0 )
		return;

	if ( left > CLOCK_SPIN ) {

		linux_time until = linux_span ( deadline - CLOCK_SPIN );
		int64_t result = linux_call ( LINUX_CALL_CLOCK_NANOSLEEP, LINUX_CLOCK_MONOTONIC, LINUX_TIMER_ABSTIME, &until, nullptr );

		while ( result == -LINUX_EINTR )
			result = linux_call ( LINUX_CALL_CLOCK_NANOSLEEP, LINUX_CLOCK_MONOTONIC, LINUX_TIMER_ABSTIME, &until, nullptr );

	}

	while ( clock_now ( ) < deadline )
		linux_call ( LINUX_CALL_SCHED_YIELD );

}

#endif