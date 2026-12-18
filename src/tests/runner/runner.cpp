#include "tests/runner/runner.h"
#include "tests/suite/suite.h"
#include "tests/areas/areas.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"

int32_t tests::run_all ( const char* only ) {

	int32_t ran = 0;
	int32_t passed = 0;
	int64_t began = os::clock_now ( );

	{

		suite all;

		areas_add ( all );

		for ( const entry& each : all.entries ) {

			if ( only && only [ 0 ] && stock::text ( each.name ).find ( only ) < 0 )
				continue;

			stock::writer line;
			int64_t blocks = 0;
			int64_t left = 0;
			bool fine = false;

			{

				check report;

				blocks = stock::memory_blocks ( );
				each.run ( report );
				left = stock::memory_blocks ( ) - report.failures.count ( ) - ( report.failures.data ( ) ? 1 : 0 );

				if ( left != blocks ) {

					stock::writer leak;

					leak.add ( "left " ).number ( left - blocks ).add ( " memory blocks behind" );
					report.failures.push ( leak.take ( ) );

				}

				fine = report.failures.empty ( );
				line.add ( fine ? "ok    " : "FAIL  " ).add ( each.name ).letter ( '\n' );

				for ( const stock::text& why : report.failures )
					line.add ( "  " ).add ( why ).letter ( '\n' );

			}

			os::console_write ( line.get ( ), line.size ( ) );
			ran++;
			passed += fine ? 1 : 0;

		}

	}

	stock::writer summary;

	summary.number ( passed ).add ( " of " ).number ( ran ).add ( " passed in " ).fixed ( static_cast < double > ( os::clock_now ( ) - began ) / 1000000000.0, 2 ).add ( " s\n" );
	os::console_write ( summary.get ( ), summary.size ( ) );

	return ran > 0 && passed == ran ? 0 : 1;

}