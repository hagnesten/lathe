#include "program/measure/measure.h"
#include "jobs/pool/pool.h"
#include "jobs/loops/loops.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/text/text.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "os/process/control/control.h"

int32_t program::measure ( const char* what ) {

	stock::text asked ( what ? what : "" );
	stock::writer out;
	bool known = false;

	if ( asked.empty ( ) || asked == "jobs" ) {

		measure_jobs ( out );
		known = true;

	}

	if ( !known )
		out.add ( "nothing to measure by that name\n" );

	os::console_write ( out.get ( ), out.size ( ) );

	return known ? 0 : 1;

}

void program::measure_jobs ( stock::writer& out ) {

	uint32_t* numbers = static_cast < uint32_t* > ( stock::allocate ( MEASURE_SUM_COUNT * static_cast < int64_t > ( sizeof ( uint32_t ) ), stock::memory_tag::JOBS ) );
	uint64_t state = 0x9E3779B97F4A7C15ull;

	if ( !numbers )
		return;

	for ( int64_t i = 0; i < MEASURE_SUM_COUNT; i++ )
		numbers [ i ] = static_cast < uint32_t > ( jobs::pool_random ( state ) );

	out.add ( "logical processors: " ).number ( os::processor_count ( ) ).add ( "\n\nparallel sum of " ).number ( MEASURE_SUM_COUNT ).add ( " 32-bit numbers, best of " ).number ( MEASURE_ROUNDS ).add ( "\n" );
	measure_sum ( out, numbers, false );
	out.add ( "\nthe same sum with each number mixed first\n" );
	measure_sum ( out, numbers, true );
	stock::release ( numbers );

}

void program::measure_sum ( stock::writer& out, const uint32_t* numbers, bool mixed ) {

	const int32_t sizes [ 5 ] = { 1, 2, 4, 8, 16 };
	int64_t alone = 0;

	for ( int32_t size : sizes ) {

		jobs::pool on;
		int64_t best = -1;
		uint64_t total = 0;

		on.start ( size );

		for ( int32_t round = 0; round < MEASURE_ROUNDS; round++ ) {

			int64_t began = os::clock_now ( );

			total = jobs::parallel_reduce ( on, MEASURE_SUM_COUNT, 65536, 0ull, [ numbers, mixed ] ( const jobs::piece& part ) {

				uint64_t sum = 0;

				for ( int64_t i = part.begin; i < part.end; i++ )
					sum += mixed ? measure_mix ( numbers [ i ] ) : numbers [ i ];

				return sum;

			}, [ ] ( uint64_t a, uint64_t b ) {

				return a + b;

			} );

			int64_t taken = os::clock_now ( ) - began;

			if ( best < 0 || taken < best )
				best = taken;

		}

		on.stop ( );

		if ( size == 1 )
			alone = best;

		out.add ( size < 10 ? "   " : "  " ).number ( size ).add ( size == 1 ? " worker   " : " workers  " ).fixed ( static_cast < double > ( best ) / 1000000.0, 2 ).add ( " ms  " ).fixed ( static_cast < double > ( alone ) / static_cast < double > ( best ), 2 ).add ( "x  sum " ).number ( static_cast < int64_t > ( total ) ).add ( "\n" );

	}

}

uint32_t program::measure_mix ( uint32_t value ) {

	for ( int32_t round = 0; round < 4; round++ ) {

		value ^= value >> 16;
		value *= 0x7FEB352Du;
		value ^= value >> 15;
		value *= 0x846CA68Bu;

	}

	return value ^ ( value >> 16 );

}