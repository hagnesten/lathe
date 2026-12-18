#include "proof/runner/runner.h"
#include "proof/suite/suite.h"
#include "proof/areas/areas.h"
#include "base/memory/memory.h"
#include "base/writer/writer.h"
#include "host/clock/clock.h"
#include "host/console/console.h"

int32_t proof::run_all ( const char* only ) {

	int32_t ran = 0;
	int32_t passed = 0;
	int64_t began = host::clock_now ( );

	{

		suite all;

		areas_add ( all );

		for ( const entry& each : all.entries ) {

			if ( only && only [ 0 ] && base::text ( each.name ).find ( only ) < 0 )
				continue;

			base::writer line;
			int64_t blocks = 0;
			int64_t left = 0;
			bool fine = false;

			{

				check report;

				blocks = base::memory_blocks ( );
				each.run ( report );
				left = base::memory_blocks ( ) - report.failures.count ( ) - ( report.failures.data ( ) ? 1 : 0 );

				if ( left != blocks ) {

					base::writer leak;

					leak.add ( "left " ).number ( left - blocks ).add ( " memory blocks behind" );
					report.failures.push ( leak.take ( ) );

				}

				fine = report.failures.empty ( );
				line.add ( fine ? "ok    " : "FAIL  " ).add ( each.name ).letter ( '\n' );

				for ( const base::text& why : report.failures )
					line.add ( "  " ).add ( why ).letter ( '\n' );

			}

			host::console_write ( line.get ( ), line.size ( ) );
			ran++;
			passed += fine ? 1 : 0;

		}

	}

	base::writer summary;

	summary.number ( passed ).add ( " of " ).number ( ran ).add ( " passed in " ).fixed ( static_cast < double > ( host::clock_now ( ) - began ) / 1000000000.0, 2 ).add ( " s\n" );
	host::console_write ( summary.get ( ), summary.size ( ) );

	return ran > 0 && passed == ran ? 0 : 1;

}