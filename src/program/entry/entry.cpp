#include "program/entry/entry.h"
#include "program/commands/commands.h"
#include "host/arguments/arguments.h"
#include "host/console/console.h"
#include "host/process/process.h"

int32_t program::begin ( ) {

	base::list < base::text > arguments;

	host::console_begin ( );
	host::arguments_read ( arguments );

	return run ( arguments );

}

void start ( ) {

	host::process_exit ( program::begin ( ) );

}