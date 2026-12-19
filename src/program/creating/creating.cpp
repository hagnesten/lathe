#include "program/creating/creating.h"
#include "workshop/starter/starter.h"
#include "os/process/console/console.h"
#include "stock/strings/writer/writer.h"

int32_t program::creating_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	stock::text project;
	stock::text why;

	if ( arguments.count ( ) < 4 ) {

		out.add ( "usage: lathe new <folder> <name>\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	if ( !workshop::starter_make ( arguments [ 2 ], arguments [ 3 ], project, why ) ) {

		out.add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	out.add ( "made " ).add ( project ).letter ( '\n' );
	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}