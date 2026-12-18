#include "program/compiling/compiling.h"
#include "code/compile/command/command.h"
#include "os/process/console/console.h"
#include "stock/strings/writer/writer.h"

int32_t program::compiling_run ( const stock::list < stock::text >& arguments ) {

	code::command_options options;
	stock::writer out;
	stock::writer why;

	if ( !code::command_parse ( arguments, 2, options, why ) ) {

		out.add ( "lathe cc: " ).add ( why.get ( ), why.size ( ) ).letter ( '\n' ).add ( code::command_usage ( ) );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	int32_t result = code::command_run ( options, out );

	os::console_write ( out.get ( ), out.size ( ) );

	return result;

}