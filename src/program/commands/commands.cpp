#include "program/commands/commands.h"
#include "program/version/version.h"
#include "proof/runner/runner.h"
#include "base/writer/writer.h"
#include "host/console/console.h"

const char* program::option_value ( const base::list < base::text >& arguments, const char* name ) {

	for ( int32_t i = 1; i + 1 < arguments.count ( ); i++ )
		if ( arguments [ i ] == name )
			return arguments [ i + 1 ].get ( );

	return nullptr;

}

bool program::option_given ( const base::list < base::text >& arguments, const char* name ) {

	for ( int32_t i = 1; i < arguments.count ( ); i++ )
		if ( arguments [ i ] == name )
			return true;

	return false;

}

int32_t program::run ( const base::list < base::text >& arguments ) {

	if ( option_given ( arguments, "--self-test" ) )
		return proof::run_all ( option_value ( arguments, "--only" ) );

	base::writer out;

	out.add ( "Lathe " LATHE_VERSION "\n" );

	if ( !option_given ( arguments, "--version" ) )
		out.add ( "\nusage:\n  lathe --self-test [--only name]   run the self-tests\n  lathe --version                    print the version\n" );

	host::console_write ( out.get ( ), out.size ( ) );

	return 0;

}