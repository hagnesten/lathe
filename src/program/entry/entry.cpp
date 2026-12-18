#include "program/entry/entry.h"
#include "program/commands/commands.h"
#include "os/process/arguments/arguments.h"
#include "os/process/console/console.h"
#include "os/process/control/control.h"

int32_t program::begin ( ) {

	stock::list < stock::text > arguments;

	os::console_begin ( );
	os::arguments_read ( arguments );

	return run ( arguments );

}

void start ( ) {

	os::process_exit ( program::begin ( ) );

}