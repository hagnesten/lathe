#include "program/modding/modding.h"
#include "program/commands/commands.h"
#include "ship/manifest/manifest.h"
#include "ship/mods/mods.h"
#include "content/packs/listing/listing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "stock/strings/paths/paths.h"

int32_t program::modding_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	const char* folder = arguments.count ( ) > 2 && !arguments [ 2 ].starts ( "-" ) ? arguments [ 2 ].get ( ) : nullptr;
	const char* words [ 5 ] = { "--title", "--author", "--version", "--about", "--game" };
	const char* to = option_value ( arguments, "--out" );
	ship::mod_about about;
	stock::text* values [ 5 ] = { &about.title, &about.author, &about.version, &about.about, &about.game };
	stock::text why;
	int32_t files = 0;

	if ( !folder ) {

		out.add ( "usage: lathe mod <folder> --title <text> [--game name] [--author name] [--version text] [--about text] [--out file.billet]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	for ( int32_t i = 0; i < 5; i++ )
		if ( const char* value = option_value ( arguments, words [ i ] ) )
			*values [ i ] = stock::text ( value );

	stock::text from = stock::path_normalize ( stock::text ( folder ) );
	stock::text file = to ? stock::text ( to ) : stock::writer ( ).add ( from ).add ( BILLET_ENDING ).take ( );

	if ( about.title.empty ( ) && !os::file_exists ( stock::path_join ( from, MODS_ABOUT ) ) )
		about.title = stock::path_name ( from );

	bool fine = file.ends ( BILLET_ENDING ) && ship::mods_make ( from, file, about, files, why );

	if ( fine )
		out.add ( "wrote " ).add ( file ).add ( " with " ).number ( files ).add ( files == 1 ? " file" : " files" ).add ( "; put it into the game's mods folder\n" );
	else
		out.add ( why.empty ( ) ? "a mod's file ends in .billet" : why.get ( ) ).letter ( '\n' );

	os::console_write ( out.get ( ), out.size ( ) );

	return fine ? 0 : 1;

}

bool program::modding_asked ( const stock::list < stock::text >& arguments ) {

	return option_given ( arguments, "--mods" ) || option_value ( arguments, "--mod-on" ) || option_value ( arguments, "--mod-off" ) || option_value ( arguments, "--mod-last" );

}

int32_t program::modding_switch ( const stock::text& game, const stock::list < stock::text >& arguments, stock::writer& out ) {

	ship::game_manifest manifest;
	stock::list < ship::game_mod > all;
	stock::list < uint8_t > bytes;
	stock::text settings;
	stock::text why;
	const char* on = option_value ( arguments, "--mod-on" );
	const char* off = option_value ( arguments, "--mod-off" );
	const char* last = option_value ( arguments, "--mod-last" );
	bool fine = os::file_load ( game, bytes ) == os::file_error::NONE && ship::manifest_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), manifest, why );

	if ( fine && os::folder_settings ( manifest.name.get ( ), settings ) != os::file_error::NONE ) {

		why = stock::text ( "there is no settings folder" );
		fine = false;

	}

	if ( fine )
		ship::mods_look ( stock::path_parent ( stock::path_normalize ( game ) ), settings, manifest.name, all );

	fine = fine && ( !on || ship::mods_switch ( settings, all, stock::text ( on ), true, why ) );
	fine = fine && ( !off || ship::mods_switch ( settings, all, stock::text ( off ), false, why ) );
	fine = fine && ( !last || ship::mods_move ( settings, all, stock::text ( last ), all.count ( ), why ) );

	if ( !fine )
		out.add ( why.empty ( ) ? "the game cannot be read" : why.get ( ) ).letter ( '\n' );
	else if ( all.empty ( ) )
		out.add ( "there are no mods; they go into " ).add ( stock::path_join ( settings, MODS_FOLDER ) ).letter ( '\n' );
	else
		ship::mods_list_write ( all, out );

	return fine ? 0 : 1;

}