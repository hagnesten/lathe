#include "base/check/check.h"
#include "host/console/console.h"
#include "host/process/process.h"

void base::check_failed ( const char* what, const char* file, int32_t line ) {

	char digits [ 12 ];
	int32_t count = 0;
	int32_t what_size = 0;
	int32_t file_size = 0;

	while ( what [ what_size ] )
		what_size++;

	while ( file [ file_size ] )
		file_size++;

	for ( int32_t left = line; left > 0 || count == 0; left /= 10 )
		digits [ count++ ] = static_cast < char > ( '0' + left % 10 );

	for ( int32_t i = 0; i < count / 2; i++ ) {

		char held = digits [ i ];

		digits [ i ] = digits [ count - 1 - i ];
		digits [ count - 1 - i ] = held;

	}

	host::console_error ( "check failed: ", 14 );
	host::console_error ( what, what_size );
	host::console_error ( " at ", 4 );
	host::console_error ( file, file_size );
	host::console_error ( ":", 1 );
	host::console_error ( digits, count );
	host::console_error ( "\n", 1 );
	host::process_exit ( 3 );

}