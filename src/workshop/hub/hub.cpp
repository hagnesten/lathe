#include "workshop/hub/hub.h"
#include "workshop/project/project.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::hub_find ( const stock::text& root, const stock::text& recent, stock::list < hub_entry >& out ) {

	stock::list < stock::text > remembered;

	out.clear ( );
	hub_read_recent ( recent, remembered );

	for ( const stock::text& path : remembered ) {

		project found;
		stock::text why;

		if ( !hub_has ( out, path ) && project_open ( path, found, why ) ) {

			hub_entry made;

			made.name = found.name;
			made.path = found.file;
			made.place = hub_place ( found.file, stock::text ( ) );
			out.push ( made );

		}

	}

	stock::text samples = stock::path_join ( root, "samples" );
	stock::list < os::folder_entry > games;

	if ( os::folder_list ( samples, games ) != os::file_error::NONE )
		return;

	os::folder_sort ( games );

	for ( const os::folder_entry& game : games ) {

		if ( !game.folder )
			continue;

		stock::text folder = stock::path_join ( stock::path_join ( samples, game.name ), "project" );
		stock::list < os::folder_entry > files;

		if ( os::folder_list ( folder, files ) != os::file_error::NONE )
			continue;

		for ( const os::folder_entry& file : files ) {

			project found;
			stock::text why;
			stock::text path = stock::path_join ( folder, file.name );

			if ( file.folder || !file.name.ends ( ".project" ) || !project_open ( path, found, why ) || hub_has ( out, found.file ) )
				continue;

			hub_entry made;

			made.name = found.name;
			made.path = found.file;
			made.place = hub_place ( found.file, root );
			made.sample = true;
			out.push ( made );

		}

	}

}

stock::text workshop::hub_place ( const stock::text& project_file, const stock::text& root ) {

	stock::text folder = stock::path_parent ( project_file );

	if ( stock::path_name ( folder ) == "project" )
		folder = stock::path_parent ( folder );

	if ( root.empty ( ) || folder.size ( ) <= root.size ( ) + 1 || !folder.starts ( root.get ( ) ) )
		return folder;

	char after = folder.get ( ) [ root.size ( ) ];

	if ( after != '/' && after != '\\' )
		return folder;

	return folder.part ( root.size ( ) + 1, folder.size ( ) - root.size ( ) - 1 );

}

void workshop::hub_read_recent ( const stock::text& recent, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;

	out.clear ( );

	if ( recent.empty ( ) || os::file_load ( recent, bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return;

	if ( stock::lines_count ( document ) < 1 || !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "recent" ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		const stock::lines_token* token = stock::lines_token_at ( document, line, 1 );

		if ( stock::lines_word_is ( document, line, 0, "project" ) && token && token->kind == stock::lines_kind::TEXT )
			out.push ( stock::text ( stock::lines_letters ( document, token ), token->text_size ) );

	}

}

bool workshop::hub_remember ( const stock::text& recent, const stock::text& project_path ) {

	stock::list < stock::text > known;
	stock::lines_writer out;

	hub_read_recent ( recent, known );
	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "recent" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );
	stock::lines_word ( out, "project" );
	stock::lines_text ( out, project_path.get ( ), project_path.size ( ) );
	stock::lines_end ( out );

	int32_t kept = 1;

	for ( const stock::text& one : known ) {

		if ( one == project_path || kept >= HUB_RECENT_MOST )
			continue;

		stock::lines_word ( out, "project" );
		stock::lines_text ( out, one.get ( ), one.size ( ) );
		stock::lines_end ( out );
		kept++;

	}

	stock::text folder = stock::path_parent ( recent );

	if ( !os::file_is_folder ( folder ) && os::folder_create ( folder ) != os::file_error::NONE )
		return false;

	return os::file_replace ( recent, out.out.get ( ), out.out.size ( ) ) == os::file_error::NONE;

}

bool workshop::hub_recent_file ( stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( "Lathe", settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, HUB_RECENT_FILE );

	return true;

}

bool workshop::hub_has ( const stock::list < hub_entry >& entries, const stock::text& path ) {

	for ( const hub_entry& one : entries )
		if ( one.path == path )
			return true;

	return false;

}