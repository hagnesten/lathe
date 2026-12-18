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

	if ( asked.empty ( ) || asked == "memory" ) {

		if ( known )
			out.add ( "\n" );

		measure_memory ( out );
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

void program::measure_memory ( stock::writer& out ) {

	const int32_t counts [ 2 ] = { 1, MEASURE_MEMORY_THREADS };

	out.add ( "allocate and release, sizes 1 to 512 bytes, " ).number ( MEASURE_MEMORY_RING ).add ( " blocks alive per thread, best of 3\n" );

	for ( int32_t threads : counts ) {

		int64_t best = -1;

		for ( int32_t round = 0; round < 3; round++ ) {

			os::thread crew [ MEASURE_MEMORY_THREADS ];
			measure_memory_hand hands [ MEASURE_MEMORY_THREADS ];
			int64_t began = os::clock_now ( );

			for ( int32_t i = 0; i < threads; i++ ) {

				hands [ i ].steps = MEASURE_MEMORY_STEPS;
				hands [ i ].random = 0x9E3779B97F4A7C15ull * static_cast < uint64_t > ( i + 1 );
				crew [ i ].start ( measure_memory_run, &hands [ i ] );

			}

			for ( int32_t i = 0; i < threads; i++ )
				crew [ i ].join ( );

			int64_t taken = os::clock_now ( ) - began;

			if ( best < 0 || taken < best )
				best = taken;

		}

		double rate = static_cast < double > ( MEASURE_MEMORY_STEPS ) * threads / ( static_cast < double > ( best ) / 1000000000.0 );

		out.add ( threads < 10 ? "   " : "  " ).number ( threads ).add ( threads == 1 ? " thread   " : " threads  " ).fixed ( rate / 1000000.0, 1 ).add ( " million per second\n" );

	}

}

void program::measure_memory_run ( void* given ) {

	measure_memory_hand& hand = *static_cast < measure_memory_hand* > ( given );
	void* ring [ MEASURE_MEMORY_RING ] = { };

	for ( int64_t step = 0; step < hand.steps; step++ ) {

		int32_t at = static_cast < int32_t > ( step % MEASURE_MEMORY_RING );
		int64_t size = 1 + static_cast < int64_t > ( jobs::pool_random ( hand.random ) % 512 );

		stock::release ( ring [ at ] );
		ring [ at ] = stock::allocate ( size, stock::memory_tag::GENERAL );

		if ( ring [ at ] )
			static_cast < uint8_t* > ( ring [ at ] ) [ 0 ] = static_cast < uint8_t > ( step );

	}

	for ( void* block : ring )
		stock::release ( block );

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