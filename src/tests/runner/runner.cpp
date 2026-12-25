#include "tests/runner/runner.h"
#include "tests/suite/suite.h"
#include "tests/areas/areas.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "os/window/window_peer/window_peer.h"
#include "os/process/environment/environment.h"

bool tests::runner_wants ( const stock::text& only, const stock::text& name ) {

	int32_t from = 0;

	for ( int32_t i = 0; i <= only.size ( ); i++ ) {

		if ( i < only.size ( ) && only [ i ] != ',' )
			continue;

		if ( i > from && name.find ( only.part ( from, i - from ).get ( ) ) >= 0 )
			return true;

		from = i + 1;

	}

	return only.empty ( );

}

bool tests::runner_names ( const stock::text& only, const stock::text& name ) {

	return stock::writer ( ).letter ( ',' ).add ( only ).letter ( ',' ).take ( ).find ( stock::writer ( ).letter ( ',' ).add ( name ).letter ( ',' ).get ( ) ) >= 0;

}

int32_t tests::run_all ( const char* only ) {

	int32_t ran = 0;
	int32_t passed = 0;
	int32_t skipped = 0;
	int64_t began = os::clock_now ( );
	os::window_hold held;
	stock::text modifiers;
	bool had_modifiers = os::environment_get ( "XMODIFIERS", modifiers );

	os::environment_set ( "XMODIFIERS", nullptr );
	os::window_hold_begin ( held );

	{

		suite all;

		areas_add ( all );

		for ( const entry& each : all.entries ) {

			if ( !runner_wants ( stock::text ( only ), stock::text ( each.name ) ) )
				continue;

			stock::writer line;
			int64_t blocks = 0;
			int64_t left = 0;
			bool fine = false;
			bool skip = false;

			{

				check report;

				blocks = stock::memory_blocks ( );
				check_now = &report;
				report.asked = runner_names ( stock::text ( only ), stock::text ( each.name ) );

				if ( each.timed && !SUITE_TIMES )
					report.skip ( "speed is tested in the Full build only" );
				else
					each.run ( report );

				check_now = nullptr;
				left = stock::memory_blocks ( ) - report.failures.count ( ) - ( report.failures.data ( ) ? 1 : 0 ) - ( report.skipped.empty ( ) ? 0 : 1 );

				if ( left != blocks ) {

					stock::writer leak;

					leak.add ( "left " ).number ( left - blocks ).add ( " memory blocks behind" );
					report.failures.push ( leak.take ( ) );

				}

				fine = report.failures.empty ( );
				skip = fine && !report.skipped.empty ( );

				if ( skip )
					line.add ( "skip  " ).add ( each.name ).letter ( '\n' ).add ( "  " ).add ( report.skipped ).letter ( '\n' );
				else
					line.add ( fine ? "ok    " : "FAIL  " ).add ( each.name ).letter ( '\n' );

				for ( const stock::text& why : report.failures )
					line.add ( "  " ).add ( why ).letter ( '\n' );

			}

			os::console_write ( line.get ( ), line.size ( ) );

			if ( skip ) {

				skipped++;

				continue;

			}

			ran++;
			passed += fine ? 1 : 0;

		}

	}

	os::window_hold_end ( held );
	os::environment_set ( "XMODIFIERS", had_modifiers ? modifiers.get ( ) : nullptr );

	stock::writer summary;

	summary.number ( passed ).add ( " of " ).number ( ran ).add ( " passed in " ).fixed ( static_cast < double > ( os::clock_now ( ) - began ) / 1000000000.0, 2 ).add ( " s" );

	if ( skipped > 0 )
		summary.add ( ", " ).number ( skipped ).add ( " skipped" );

	summary.letter ( '\n' );
	os::console_write ( summary.get ( ), summary.size ( ) );

	return ( ran > 0 || skipped > 0 ) && passed == ran ? 0 : 1;

}