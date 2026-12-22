#include "program/entry/entry.h"
#include "program/commands/commands.h"
#include "stock/memory/remains/remains.h"
#include "os/process/arguments/arguments.h"
#include "os/process/console/console.h"
#include "os/process/control/control.h"

int32_t program::begin ( bool& leaks ) {

	stock::list < stock::text > arguments;

	os::console_begin ( );
	os::arguments_read ( arguments );
	leaks = option_given ( arguments, "--leaks" );

	return run ( arguments );

}

int32_t program::leave ( int32_t code ) {

	stock::memory_remains left;

	stock::remains_read ( left );

	stock::writer said;

	stock::remains_write ( left, said );
	os::console_error ( said.get ( ), said.size ( ) );

	return code == 0 && stock::remains_blocks ( left ) != 0 ? 1 : code;

}

void start ( ) {

	bool leaks = false;
	int32_t code = program::begin ( leaks );

	os::process_exit ( leaks ? program::leave ( code ) : code );

}