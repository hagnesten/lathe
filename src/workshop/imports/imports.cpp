#include "workshop/imports/imports.h"
#include "workshop/browsing/browsing.h"
#include "workshop/listing/listing.h"
#include "content/importing/importing.h"
#include "content/database/database.h"
#include "content/naming/naming.h"
#include "world/assets/assets.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::imports_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > taken;
	action_definition made;

	taken.push ( actions_argument ( "files", argument_kind::TEXT, "The files or folders to bring in, in full, split by |", true, nullptr ) );
	taken.push ( actions_argument ( "folder", argument_kind::TEXT, "A folder inside the game's folder, named from it (art/heroes) or in full; the folder the Content view shows when left out, else the game's folder", false, "" ) );

	made.journaled = false;
	made.needs = ACTION_NEEDS_PROJECT;
	made.name = stock::text ( "content_import" );
	made.title = stock::text ( "Import files" );
	made.description = stock::text ( "Copies files and folders into the game's content and gives every picture, model, sound and font a .asset file beside it with its permanent id and import settings. A name already taken gets a number." );
	made.menu = stock::text ( "Game/Import files" );
	made.keywords = stock::text ( "import add bring copy assets files drag drop" );
	made.arguments = taken;
	made.run = imports_files;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "content_scan" );
	made.title = stock::text ( "Scan content" );
	made.description = stock::text ( "Walks the game's folder and keeps every asset's .asset file right: new files get one with a new id, a file moved without it takes the one it left behind when the name is the same, a copied id gets a new one, and .asset files whose file is gone are removed." );
	made.menu = stock::text ( "Game/Scan content" );
	made.keywords = stock::text ( "refresh reimport assets ids database sidecar" );
	made.run = imports_scan;
	actions_register ( registry, made, why );

	made.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW;
	made.name = stock::text ( "content_import_pick" );
	made.title = stock::text ( "Import" );
	made.description = stock::text ( "Opens the system's file dialog to pick files to import into the folder the Content view shows." );
	made.menu = stock::text ( "Game/Import" );
	made.keywords = stock::text ( "import add browse dialog open assets files" );
	made.run = imports_ask;
	actions_register ( registry, made, why );

}

void workshop::imports_split ( const char* given, stock::list < stock::text >& out ) {

	stock::text all ( given ? given : "" );
	int32_t from = 0;

	out.clear ( );

	for ( int32_t at = 0; at <= all.size ( ); at++ ) {

		if ( at < all.size ( ) && all [ at ] != IMPORTS_SPLIT )
			continue;

		int32_t first = from;
		int32_t last = at;

		while ( first < last && ( all [ first ] == ' ' || all [ first ] == '\t' ) )
			first++;

		while ( last > first && ( all [ last - 1 ] == ' ' || all [ last - 1 ] == '\t' ) )
			last--;

		if ( last > first )
			out.push ( all.part ( first, last - first ) );

		from = at + 1;

	}

}

bool workshop::imports_files ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	stock::text folder;

	imports_split ( given.get ( "files" ), files );

	if ( files.empty ( ) ) {

		out.message = stock::text ( "no files were named" );

		return false;

	}

	if ( !imports_folder ( at, given.get ( "folder" ), folder, out.message ) )
		return false;

	if ( at.intake )
		at.intake->worker.join ( );

	content::importing_files ( files, folder, done );

	return imports_report ( done, folder, out );

}

bool workshop::imports_folder ( const action_context& at, const char* named, stock::text& folder, stock::text& why ) {

	if ( ( !named || !named [ 0 ] ) && at.content && stock::path_holds ( browsing_root ( *at.game ), *at.content ) )
		named = at.content->get ( );

	return browsing_folder ( at, named, folder, why );

}

int32_t workshop::imports_follow ( const content::asset_database& base, world::world& in ) {

	int32_t followed = world::assets_follow ( in, content::naming_look, &base );

	for ( const content::asset_record& record : base.records )
		world::assets_learn ( in, content::naming_value ( base, record ), content::ids_text ( record.id ) );

	return followed;

}

bool workshop::imports_report ( const stock::list < content::import_result >& done, const stock::text& folder, action_result& out ) {

	int32_t fine = 0;
	int32_t tried = 0;
	stock::text first_why;
	stock::writer lines;

	for ( const content::import_result& one : done ) {

		if ( one.folder )
			continue;

		tried++;

		if ( one.fine ) {

			fine++;
			lines.add ( one.to ).letter ( '\t' ).add ( content::kinds_name ( one.kind ) ).letter ( '\t' ).add ( content::ids_empty ( one.id ) ? "-" : content::ids_text ( one.id ).get ( ) ).letter ( '\n' );

			continue;

		}

		if ( first_why.empty ( ) )
			first_why = one.why;

	}

	for ( const content::import_result& one : done )
		if ( one.folder && !one.fine && first_why.empty ( ) )
			first_why = one.why;

	out.value = stock::text ( lines.get ( ), lines.size ( ) );

	stock::writer said;

	said.add ( "imported " ).number ( fine );

	if ( fine != tried )
		said.add ( " of " ).number ( tried );

	said.add ( tried == 1 ? " file into " : " files into " ).add ( folder );

	if ( !first_why.empty ( ) )
		said.add ( "; " ).add ( first_why );

	out.message = stock::text ( said.get ( ) );

	return fine > 0 || ( tried == 0 && first_why.empty ( ) );

}

bool workshop::imports_scan ( action_context& at, const action_values& given, action_result& out ) {

	content::asset_database base;
	content::asset_scan report;
	stock::text root = browsing_root ( *at.game );

	if ( at.intake )
		at.intake->worker.join ( );

	if ( !content::database_scan ( base, root, report, out.message ) )
		return false;

	stock::writer lines;

	for ( const content::asset_record& one : base.records ) {

		stock::text named;

		if ( !stock::path_relative_to ( one.path, root, named ) )
			named = one.path;

		lines.add ( content::ids_text ( one.id ) ).letter ( '\t' ).add ( content::kinds_name ( one.kind ) ).letter ( '\t' ).add ( named ).letter ( '\n' );

	}

	for ( const stock::text& one : report.problems )
		lines.add ( "problem\t" ).add ( one ).letter ( '\n' );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( report.found ).add ( report.found == 1 ? " asset: " : " assets: " ).number ( report.made ).add ( " new, " ).number ( report.adopted ).add ( " moved, " ).number ( report.renewed ).add ( " given new ids, " ).number ( report.dropped ).add ( " left behind removed" ).get ( ) );

	return true;

}

bool workshop::imports_ask ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.import_asked ) {

		out.message = stock::text ( "there is no window to open the file dialog from" );

		return false;

	}

	*at.import_asked = true;
	out.message = stock::text ( "picking files to import" );

	return true;

}