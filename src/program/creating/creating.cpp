#include "program/creating/creating.h"
#include "workshop/starter/starter.h"
#include "workshop/kits/kits.h"
#include "workshop/project/project.h"
#include "workshop/sketching/sketching.h"
#include "os/process/console/console.h"
#include "stock/strings/writer/writer.h"

int32_t program::creating_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	stock::text project;
	stock::text why;

	if ( arguments.count ( ) < 4 ) {

		out.add ( "usage: lathe new <folder> <name> [starter]\nstarters: " ).add ( workshop::kits_keys ( ) ).add ( "\n\nusage: lathe new <kind> <name> [game]\nkinds: " ).add ( SKETCHING_KINDS ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	if ( workshop::sketching_find ( arguments [ 2 ] ) )
		return creating_code ( arguments );

	const workshop::starter_kit* kit = arguments.count ( ) > 4 ? workshop::kits_find ( arguments [ 4 ] ) : nullptr;

	if ( arguments.count ( ) > 4 && !kit ) {

		out.add ( "there is no starter named " ).add ( arguments [ 4 ] ).add ( "; pick one of " ).add ( workshop::kits_keys ( ) ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	if ( !workshop::starter_make ( arguments [ 2 ], arguments [ 3 ], project, why, kit ) ) {

		out.add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	out.add ( "made " ).add ( project ).letter ( '\n' );
	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}

int32_t program::creating_code ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	stock::text path;
	stock::text why;
	stock::list < stock::text > made;
	workshop::project game;
	stock::text from = arguments.count ( ) > 4 ? arguments [ 4 ] : stock::text ( "." );

	bool fine = workshop::project_locate ( from, path, why )
		&& workshop::project_open ( path, game, why )
		&& workshop::sketching_make ( game, *workshop::sketching_find ( arguments [ 2 ] ), arguments [ 3 ], stock::text ( ), made, why );

	if ( !fine )
		out.add ( why ).letter ( '\n' );

	for ( const stock::text& one : made )
		out.add ( "made " ).add ( one ).letter ( '\n' );

	os::console_write ( out.get ( ), out.size ( ) );

	return fine ? 0 : 1;

}