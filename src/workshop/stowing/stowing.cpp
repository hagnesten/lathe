#include "workshop/stowing/stowing.h"
#include "workshop/starter/starter.h"
#include "ship/manifest/manifest.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::stowing_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "starter_save",
			.title = "Save project as starter",
			.description = "Copies the project as it is on disk, with its scenes, files, controls and code, to the Starters folder beside new projects. The start page then lists it under New project. Build output and version control are left out.",
			.menu = "File/Save project as starter",
			.keywords = "template starter project copy reuse new base",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = stowing_run,
			.arguments = {
				{ .name = "name", .tip = "What the starter is called", .required = true },
				{ .name = "folder", .tip = "The folder new projects go to; the user's own Lathe folder when left out" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::stowing_run ( action_context& at, const action_values& given, action_result& out ) {

	stock::text folder ( given.get ( "folder" ) );
	stock::text name ( given.get ( "name" ) );

	if ( folder.empty ( ) && !starter_default_folder ( folder ) ) {

		out.message = stock::text ( "there is no home folder to keep starters in; name one with folder" );

		return false;

	}

	stock::text root = stock::path_join ( folder, STOWING_FOLDER );

	if ( !starter_folder ( folder, out.message ) || !starter_folder ( root, out.message ) || !stowing_save ( *at.game, root, name, out.message ) )
		return false;

	out.value = stock::path_join ( root, name );
	out.message = stock::writer ( ).add ( name ).add ( " is a starter now; New project lists it" ).take ( );

	return true;

}

void workshop::stowing_list ( const stock::text& root, stock::list < stowed_starter >& out ) {

	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( os::folder_list ( root, found ) != os::file_error::NONE )
		return;

	os::folder_sort ( found );

	for ( const os::folder_entry& one : found ) {

		stock::text folder = stock::path_join ( root, one.name );
		stock::text file;
		stock::text why;

		if ( one.folder && out.count ( ) < STOWING_MOST && project_locate ( stock::path_join ( folder, "project" ), file, why ) )
			out.push ( { one.name, folder } );

	}

}

bool workshop::stowing_save ( const project& from, const stock::text& root, const stock::text& name, stock::text& why ) {

	stock::text home = stock::path_join ( root, name );
	stock::text inside = stock::path_join ( home, "project" );
	stock::text file;
	project made = from;

	if ( !stowing_free ( home, name, why ) || !starter_folder ( home, why ) || !stowing_copy ( from.folder, inside, why ) )
		return false;

	if ( !from.module.empty ( ) ) {

		stock::text module = stock::path_normalize ( project_path ( from, from.module ) );

		if ( !stock::path_holds ( stock::path_normalize ( from.folder ), module ) ) {

			if ( !stowing_copy ( module, stock::path_join ( home, "module" ), why ) )
				return false;

			made.module = stock::text ( "../module" );

		}

	}

	return stowing_name ( inside, stock::path_name ( from.file ), made, name, file, why );

}

bool workshop::stowing_make ( const stowed_starter& from, const stock::text& folder, const stock::text& name, stock::text& project_file, stock::text& why ) {

	stock::text home = stock::path_join ( folder, name );
	stock::text inside = stock::path_join ( home, "project" );
	stock::text file;
	project made;

	if ( !stowing_free ( home, name, why ) || !starter_folder ( folder, why ) || !stowing_copy ( from.folder, home, why ) )
		return false;

	if ( !project_locate ( inside, file, why ) || !project_open ( file, made, why ) )
		return false;

	return stowing_name ( inside, stock::path_name ( file ), made, name, project_file, why );

}

bool workshop::stowing_free ( const stock::text& home, const stock::text& name, stock::text& why ) {

	if ( !ship::manifest_file_name ( name ) ) {

		why = stock::text ( "the name must be a plain file name" );

		return false;

	}

	if ( os::file_exists ( home ) ) {

		why = stock::writer ( ).add ( home ).add ( " is already there; pick another name" ).take ( );

		return false;

	}

	return true;

}

bool workshop::stowing_leaves ( const stock::text& name ) {

	const char* left [ ] = { ".git", ".svn", ".vs", ".vscode", "build" };
	stock::list < stock::text > parts;

	stock::path_split ( name, 0, parts );

	for ( const stock::text& part : parts )
		for ( const char* one : left )
			if ( part == one )
				return true;

	return false;

}

bool workshop::stowing_copy ( const stock::text& from, const stock::text& to, stock::text& why ) {

	stock::list < os::folder_entry > found;

	if ( os::folder_walk ( from, found ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read the folder " ).add ( from ).take ( );

		return false;

	}

	if ( !starter_folder ( to, why ) )
		return false;

	for ( const os::folder_entry& one : found )
		if ( one.folder && !one.link && !stowing_leaves ( one.name ) && !starter_folder ( stock::path_join ( to, one.name ), why ) )
			return false;

	for ( const os::folder_entry& one : found ) {

		if ( one.folder || one.link || stowing_leaves ( one.name ) )
			continue;

		os::file_error error = os::file_copy ( stock::path_join ( from, one.name ), stock::path_join ( to, one.name ) );

		if ( error != os::file_error::NONE ) {

			why = stock::writer ( ).add ( "cannot copy " ).add ( one.name ).add ( ": " ).add ( os::file_error_name ( error ) ).take ( );

			return false;

		}

	}

	return true;

}

bool workshop::stowing_name ( const stock::text& folder, const stock::text& before, project& made, const stock::text& name, stock::text& project_file, stock::text& why ) {

	stock::lines_writer written;
	stock::text old = stock::path_join ( folder, before );

	project_file = stock::path_join ( folder, stock::writer ( ).add ( name ).add ( ".lathe" ).take ( ) );
	made.name = name;
	project_write ( made, written );

	if ( os::file_remove ( old ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot rename " ).add ( old ).take ( );

		return false;

	}

	return starter_write ( project_file, written.out.get ( ), why );

}