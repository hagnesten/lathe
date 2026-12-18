#include "workshop/browsing/browsing.h"
#include "workshop/hub/hub.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::browsing_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > list;
	stock::list < action_argument > show;

	list.push ( actions_argument ( "folder", argument_kind::TEXT, "A folder inside the game's folder, named from it (module/rules) or in full; the game's folder when left out", false, "" ) );
	show.push ( actions_argument ( "folder", argument_kind::TEXT, "A folder inside the game's folder, named from it (module/rules) or in full", true, nullptr ) );

	action_definition made;

	made.journaled = false;
	made.needs = ACTION_NEEDS_PROJECT;
	made.name = stock::text ( "content_list" );
	made.title = stock::text ( "List content" );
	made.description = stock::text ( "Lists a folder of the game's content, folders first: each entry's kind, size in bytes and name, one to a line." );
	made.menu = stock::text ( "Game/List content" );
	made.keywords = stock::text ( "files folder assets browse project" );
	made.arguments = list;
	made.run = browsing_list;
	actions_register ( registry, made, why );

	made.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW;
	made.name = stock::text ( "content_show" );
	made.title = stock::text ( "Show content" );
	made.description = stock::text ( "Shows a folder of the game's content in the Content view." );
	made.menu = stock::text ( "Game/Show content" );
	made.keywords = stock::text ( "files folder assets browse open go" );
	made.arguments = show;
	made.run = browsing_show;
	actions_register ( registry, made, why );

}

void workshop::browsing_tree ( const stock::text& root, const stock::list < stock::text >& closed, stock::list < folder_row >& out ) {

	out.clear ( );

	if ( os::file_is_folder ( root ) )
		browsing_tree_walk ( root, 0, closed, out );

}

void workshop::browsing_tree_walk ( const stock::text& folder, int32_t depth, const stock::list < stock::text >& closed, stock::list < folder_row >& out ) {

	stock::list < listing_entry > entries;
	stock::text why;
	folder_row row;

	if ( !listing_read ( folder, entries, why ) )
		entries.clear ( );

	row.path = folder;
	row.name = stock::path_name ( folder );
	row.depth = depth;

	for ( const listing_entry& one : entries )
		row.inner = row.inner || one.kind == listing_kind::FOLDER;

	out.push ( row );

	if ( closed.find ( folder ) >= 0 || depth >= BROWSING_TREE_DEEPEST )
		return;

	for ( const listing_entry& one : entries )
		if ( one.kind == listing_kind::FOLDER && out.count ( ) < BROWSING_TREE_MOST )
			browsing_tree_walk ( one.path, depth + 1, closed, out );

}

stock::text workshop::browsing_root ( const project& game ) {

	return stock::path_normalize ( hub_place ( game.file, stock::text ( ) ) );

}

bool workshop::browsing_folder ( const action_context& at, const char* given, stock::text& folder, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );

	stock::text named ( given ? given : "" );

	folder = named.empty ( ) ? root : stock::path_normalize ( stock::path_is_absolute ( named ) ? named : stock::path_join ( root, named ) );

	if ( !listing_inside ( root, folder ) ) {

		why = stock::text ( stock::writer ( ).add ( folder ).add ( " is not inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	if ( !os::file_is_folder ( folder ) ) {

		why = stock::text ( stock::writer ( ).add ( folder ).add ( " is not a folder" ).get ( ) );

		return false;

	}

	return true;

}

bool workshop::browsing_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::text folder;
	stock::list < listing_entry > entries;

	if ( !browsing_folder ( at, given.get ( "folder" ), folder, out.message ) || !listing_read ( folder, entries, out.message ) )
		return false;

	stock::writer lines;
	int32_t folders = 0;

	for ( const listing_entry& one : entries ) {

		lines.add ( listing_kind_name ( one.kind ) ).letter ( '\t' ).number ( one.size ).letter ( '\t' ).add ( one.name ).letter ( '\n' );
		folders += one.kind == listing_kind::FOLDER ? 1 : 0;

	}

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( folders ).add ( folders == 1 ? " folder and " : " folders and " ).number ( entries.count ( ) - folders ).add ( entries.count ( ) - folders == 1 ? " file in " : " files in " ).add ( folder ).get ( ) );

	return true;

}

bool workshop::browsing_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text folder;

	if ( !at.content || !browsing_folder ( at, given.get ( "folder" ), folder, out.message ) ) {

		if ( !at.content )
			out.message = stock::text ( "there is no Content view to show it in" );

		return false;

	}

	*at.content = folder;
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::CONTENT ) );
	out.message = stock::text ( stock::writer ( ).add ( "showing " ).add ( folder ).get ( ) );

	return true;

}