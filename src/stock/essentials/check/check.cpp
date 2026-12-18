#include "stock/essentials/check/check.h"
#include "os/process/console/console.h"
#include "os/process/control/control.h"

void stock::check_failed ( const char* what, const char* file, int32_t line ) {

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

	os::console_error ( "check failed: ", 14 );
	os::console_error ( what, what_size );
	os::console_error ( " at ", 4 );
	os::console_error ( file, file_size );
	os::console_error ( ":", 1 );
	os::console_error ( digits, count );
	os::console_error ( "\n", 1 );
	os::process_exit ( 3 );

}