#include "program/describing/describing.h"
#include "program/commands/commands.h"
#include "code/build/driver/driver.h"
#include "code/reflect/reference/reference.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"
#include "stock/strings/writer/writer.h"

int32_t program::describing_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	stock::text sdk;
	stock::text why;
	code::reference_page page;
	const char* save = option_value ( arguments, "--out" );

	if ( !code::build_sdk_folder ( sdk ) ) {

		out.add ( "the SDK is not beside this program\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	if ( !code::reference_gather ( sdk, page, why ) ) {

		out.add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	for ( const stock::text& name : page.missing )
		out.add ( "no words for " ).add ( name ).letter ( '\n' );

	for ( const stock::text& name : page.unknown )
		out.add ( "words for a name that is gone: " ).add ( name ).letter ( '\n' );

	out.number ( page.named ).add ( " names, " ).number ( page.missing.count ( ) ).add ( " without words\n" );

	bool fine = page.missing.empty ( ) && page.unknown.empty ( );

	if ( save ) {

		stock::writer written;

		code::reference_write ( page, written );

		if ( os::file_save ( stock::text ( save ), written.get ( ), written.size ( ) ) != os::file_error::NONE ) {

			out.add ( "cannot write " ).add ( save ).letter ( '\n' );
			fine = false;

		}

	}

	os::console_write ( out.get ( ), out.size ( ) );

	return fine ? 0 : 1;

}