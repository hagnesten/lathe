#include "workshop/filing/filing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/linking/linking.h"
#include "workshop/querying/querying.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::filing_register ( action_registry& registry ) {

	const argument_row path = { .name = "path", .tip = "A file or folder inside the game's folder, named from it or in full", .required = true };
	const uint32_t edits = ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED;
	const action_row rows [ ] = {
		{
			.name = "content_new",
			.title = "New file",
			.description = "Makes a new file in the game's folder. A scene and a header start with what they need; any other file starts empty.",
			.keywords = "create add file code script header scene text",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = filing_new,
			.arguments = { { .name = "path", .tip = "Where it goes in the game's folder, with its ending", .required = true } }
		},
		{
			.name = "content_folder",
			.title = "New folder",
			.description = "Makes a new folder in the game's folder.",
			.keywords = "create add directory",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = filing_folder,
			.arguments = { { .name = "path", .tip = "Where it goes in the game's folder", .required = true } }
		},
		{
			.name = "content_rename",
			.title = "Rename file",
			.description = "Renames a file or folder where it is. Scenes, materials, code and other files that name a renamed file name it by its new name.",
			.keywords = "rename name file folder change",
			.needs = edits,
			.journaled = false,
			.run = filing_rename,
			.arguments = { path, { .name = "name", .tip = "The new name, with its ending", .required = true } }
		},
		{
			.name = "content_duplicate",
			.title = "Duplicate file",
			.description = "Copies a file beside itself under a free name.",
			.keywords = "copy clone file again",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = filing_duplicate,
			.arguments = { path }
		},
		{
			.name = "content_delete",
			.title = "Delete file",
			.description = "Takes a file or folder out of the game. It is kept in .lathe/deleted, and content_restore brings it back.",
			.keywords = "remove erase trash file folder",
			.needs = edits,
			.journaled = false,
			.run = filing_delete,
			.arguments = { path }
		},
		{
			.name = "content_restore",
			.title = "Restore deleted file",
			.description = "Brings back the file or folder that was deleted last.",
			.keywords = "undelete recover trash bring back",
			.needs = edits,
			.journaled = false,
			.run = filing_restore
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::filing_find ( const action_context& at, const char* given, stock::text& path, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );
	stock::text held = stock::path_join ( root, stock::text ( ".lathe" ) );

	path = stock::path_normalize ( browsing_place ( *at.game, stock::text ( given ? given : "" ) ) );

	if ( stock::path_holds ( root, path ) && !( path == root ) && !stock::path_holds ( held, path ) )
		return true;

	why = stock::writer ( ).add ( path ).add ( " is not a file or folder of the game" ).take ( );

	return false;

}

bool workshop::filing_name_fits ( const stock::text& name, stock::text& why ) {

	const char* letters = name.get ( );
	bool fits = !name.empty ( ) && letters [ 0 ] != '.' && letters [ 0 ] != ' ';

	for ( int32_t i = 0; fits && i < name.size ( ); i++ )
		for ( const char* bad = "\\/:*?\"<>|"; *bad; bad++ )
			if ( letters [ i ] == *bad || static_cast < uint8_t > ( letters [ i ] ) < 32 )
				fits = false;

	if ( fits && ( letters [ name.size ( ) - 1 ] == '.' || letters [ name.size ( ) - 1 ] == ' ' ) )
		fits = false;

	if ( !fits )
		why = stock::text ( "a name needs letters, does not start with a dot, and has none of \\ / : * ? \" < > |" );

	return fits;

}

bool workshop::filing_free ( const stock::text& path, stock::text& why ) {

	os::file_facts facts;

	if ( os::file_look ( path, facts ) == os::file_error::NOT_FOUND )
		return true;

	why = stock::writer ( ).add ( "there is already a " ).add ( stock::path_name ( path ) ).take ( );

	return false;

}

stock::text workshop::filing_beside ( const stock::text& path ) {

	return stock::writer ( ).add ( path ).add ( FILING_SIDECAR ).take ( );

}

bool workshop::filing_move ( const stock::text& from, const stock::text& to, stock::text& why ) {

	os::folder_create ( stock::path_parent ( to ) );

	os::file_error error = os::file_rename ( from, to );

	if ( error != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot move " ).add ( stock::path_name ( from ) ).add ( ": " ).add ( os::file_error_name ( error ) ).take ( );

		return false;

	}

	if ( !os::file_exists ( filing_beside ( from ) ) )
		return true;

	error = os::file_rename ( filing_beside ( from ), filing_beside ( to ) );

	if ( error == os::file_error::NONE )
		return true;

	os::file_rename ( to, from );
	why = stock::writer ( ).add ( "cannot move the settings of " ).add ( stock::path_name ( from ) ).add ( ": " ).add ( os::file_error_name ( error ) ).take ( );

	return false;

}

bool workshop::filing_copy ( const stock::text& from, const stock::text& to, stock::text& why ) {

	os::file_error error = os::file_copy ( from, to );

	if ( error == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot copy " ).add ( stock::path_name ( from ) ).add ( ": " ).add ( os::file_error_name ( error ) ).take ( );

	return false;

}

bool workshop::filing_relink ( action_context& at, const stock::text& from, const stock::text& to, stock::text& why ) {

	action_values given;
	action_result done;

	given.names.push ( stock::text ( "file" ) );
	given.values.push ( from );
	given.names.push ( stock::text ( "with" ) );
	given.values.push ( to );

	if ( linking_replace ( at, given, done ) )
		return true;

	why = done.message;

	return false;

}

bool workshop::filing_new ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;

	if ( !filing_find ( at, given.get ( "path" ), path, out.message ) || !filing_name_fits ( stock::path_name ( path ), out.message ) || !filing_free ( path, out.message ) )
		return false;

	const stock::text start ( path.ends ( ".scene" ) ? "lathe scene 1\n" : path.ends ( ".h" ) ? "#pragma once\n" : "" );

	os::folder_create ( stock::path_parent ( path ) );

	os::file_error error = os::file_save ( path, start.get ( ), start.size ( ) );

	if ( error != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot make " ).add ( stock::path_name ( path ) ).add ( ": " ).add ( os::file_error_name ( error ) ).take ( );

		return false;

	}

	out.value = path;
	out.message = stock::writer ( ).add ( "made " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}

bool workshop::filing_folder ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;

	if ( !filing_find ( at, given.get ( "path" ), path, out.message ) || !filing_name_fits ( stock::path_name ( path ), out.message ) || !filing_free ( path, out.message ) )
		return false;

	os::file_error error = os::folder_create ( path );

	if ( error != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot make the folder: " ).add ( os::file_error_name ( error ) ).take ( );

		return false;

	}

	out.value = path;
	out.message = stock::writer ( ).add ( "made the folder " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}

bool workshop::filing_rename ( action_context& at, const action_values& given, action_result& out ) {

	stock::text from;
	stock::text name ( given.get ( "name" ) );

	if ( !filing_find ( at, given.get ( "path" ), from, out.message ) || !filing_name_fits ( name, out.message ) )
		return false;

	stock::text to = stock::path_join ( stock::path_parent ( from ), name );
	stock::text open = at.doc ? stock::path_normalize ( at.doc->name ) : stock::text ( );
	bool folder = os::file_is_folder ( from );
	stock::list < os::folder_entry > inside;

	bool beside = false;

	if ( at.doc )
		for ( const scene_beside& one : at.doc->beside )
			beside = beside || one.path == from || ( folder && stock::path_holds ( from, one.path ) );

	if ( beside || from == open || ( folder && !open.empty ( ) && stock::path_holds ( from, open ) ) ) {

		out.message = stock::text ( "the open scene cannot be renamed; open another one first" );

		return false;

	}

	if ( folder && os::folder_walk ( from, inside ) != os::file_error::NONE ) {

		out.message = stock::text ( "cannot read the folder" );

		return false;

	}

	if ( !filing_free ( to, out.message ) || !filing_move ( from, to, out.message ) )
		return false;

	stock::text why;
	int32_t left = 0;

	if ( !folder && !filing_relink ( at, from, to, why ) )
		left++;

	for ( const os::folder_entry& one : inside )
		if ( !one.folder && !one.name.ends ( FILING_SIDECAR ) && !filing_relink ( at, stock::path_join ( from, one.name ), stock::path_join ( to, one.name ), why ) )
			left++;

	stock::writer said;

	said.add ( stock::path_name ( from ) ).add ( " is now " ).add ( name );

	if ( left > 0 )
		said.add ( ", but not every file that names it could be changed: " ).add ( why );

	out.value = to;
	out.message = said.take ( );

	return true;

}

bool workshop::filing_duplicate ( action_context& at, const action_values& given, action_result& out ) {

	stock::text from;
	stock::text to;
	stock::text taken;

	if ( !filing_find ( at, given.get ( "path" ), from, out.message ) )
		return false;

	if ( !os::file_exists ( from ) || os::file_is_folder ( from ) ) {

		out.message = stock::text ( "only a file can be duplicated" );

		return false;

	}

	stock::text name = stock::path_name ( from );
	stock::text stem = stock::path_stem ( from );
	stock::text ending ( name.get ( ) + stem.size ( ), name.size ( ) - stem.size ( ) );

	for ( int32_t i = 2; i < FILING_TRIES; i++ ) {

		to = stock::path_join ( stock::path_parent ( from ), stock::writer ( ).add ( stem ).letter ( ' ' ).number ( i ).add ( ending ).take ( ) );

		if ( filing_free ( to, taken ) )
			break;

	}

	if ( !filing_free ( to, out.message ) || !filing_copy ( from, to, out.message ) )
		return false;

	out.value = to;
	out.message = stock::writer ( ).add ( "made " ).add ( stock::path_name ( to ) ).take ( );

	return true;

}

bool workshop::filing_delete ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text taken;
	stock::text kept;
	os::file_facts facts;

	if ( !filing_find ( at, given.get ( "path" ), path, out.message ) )
		return false;

	if ( os::file_look ( path, facts ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "there is no " ).add ( stock::path_name ( path ) ).take ( );

		return false;

	}

	stock::text open = at.doc ? stock::path_normalize ( at.doc->name ) : stock::text ( );
	stock::text file = stock::path_normalize ( at.game->file );

	if ( path == open || path == file || ( facts.folder && ( stock::path_holds ( path, file ) || ( !open.empty ( ) && stock::path_holds ( path, open ) ) ) ) ) {

		out.message = stock::text ( "the open scene and the project's own file cannot be deleted" );

		return false;

	}

	stock::text root = browsing_root ( *at.game );
	stock::text bin = stock::path_join ( root, stock::text ( FILING_DELETED ) );

	for ( int32_t i = 1; i < FILING_TRIES; i++ ) {

		kept = stock::path_join ( bin, stock::writer ( ).number ( i ).take ( ) );

		if ( filing_free ( kept, taken ) )
			break;

	}

	if ( !filing_free ( kept, taken ) ) {

		out.message = stock::text ( "the folder of deleted files is full; empty .lathe/deleted first" );

		return false;

	}

	if ( !filing_move ( path, stock::path_join ( kept, querying_relative ( root, path ) ), out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "deleted " ).add ( stock::path_name ( path ) ).add ( "; Restore deleted file brings it back" ).take ( );

	return true;

}

bool workshop::filing_restore ( action_context& at, const action_values&, action_result& out ) {

	stock::text root = browsing_root ( *at.game );
	stock::text bin = stock::path_join ( root, stock::text ( FILING_DELETED ) );
	stock::text kept;
	stock::text taken;
	stock::list < os::folder_entry > inside;

	for ( int32_t i = 1; i < FILING_TRIES; i++ ) {

		stock::text next = stock::path_join ( bin, stock::writer ( ).number ( i ).take ( ) );

		if ( filing_free ( next, taken ) )
			break;

		kept = next;

	}

	if ( kept.empty ( ) || os::folder_walk ( kept, inside ) != os::file_error::NONE ) {

		out.message = stock::text ( "nothing was deleted" );

		return false;

	}

	for ( const os::folder_entry& one : inside )
		if ( !one.folder && !filing_free ( stock::path_join ( root, one.name ), out.message ) )
			return false;

	int32_t files = 0;

	for ( const os::folder_entry& one : inside ) {

		stock::text to = stock::path_join ( root, one.name );

		if ( one.folder ) {

			os::folder_create ( to );

			continue;

		}

		os::folder_create ( stock::path_parent ( to ) );

		os::file_error error = os::file_rename ( stock::path_join ( kept, one.name ), to );

		if ( error != os::file_error::NONE ) {

			out.message = stock::writer ( ).add ( "cannot bring back " ).add ( one.name ).add ( ": " ).add ( os::file_error_name ( error ) ).take ( );

			return false;

		}

		files += one.name.ends ( FILING_SIDECAR ) ? 0 : 1;

	}

	os::folder_remove_tree ( kept );
	out.message = stock::writer ( ).add ( "brought back " ).number ( files ).add ( files == 1 ? " file" : " files" ).take ( );

	return true;

}