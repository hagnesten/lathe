#include "workshop/hub/hub.h"
#include "workshop/project/project.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::hub_find ( const stock::text& recent, stock::list < hub_entry >& out ) {

	stock::list < hub_recent > remembered;

	out.clear ( );
	hub_read_recent ( recent, remembered );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( const hub_recent& one : remembered ) {

			project found;
			stock::text why;

			if ( one.pinned != ( pass == 0 ) || hub_has ( out, one.path ) || !project_open ( one.path, found, why ) )
				continue;

			hub_entry made;

			made.name = found.name;
			made.path = found.file;
			made.place = hub_place ( found.file, stock::text ( ) );
			made.opened = one.opened;
			made.pinned = one.pinned;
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

void workshop::hub_read_recent ( const stock::text& recent, stock::list < hub_recent >& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;

	out.clear ( );

	if ( recent.empty ( ) || os::file_load ( recent, bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return;

	if ( stock::lines_count ( document ) < 1 || !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "recent" ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		const stock::lines_token* token = stock::lines_token_at ( document, line, 1 );

		if ( !stock::lines_word_is ( document, line, 0, "project" ) || !token || token->kind != stock::lines_kind::TEXT )
			continue;

		hub_recent made;

		made.path = stock::text ( stock::lines_letters ( document, token ), token->text_size );

		for ( int32_t i = 2; i < stock::lines_tokens ( document, line ); i++ ) {

			const stock::lines_token* more = stock::lines_token_at ( document, line, i );

			if ( more && more->kind == stock::lines_kind::NUMBER && more->whole )
				made.opened = more->integer;
			else if ( stock::lines_word_is ( document, line, i, "pinned" ) )
				made.pinned = true;

		}

		out.push ( made );

	}

}

bool workshop::hub_write_recent ( const stock::text& recent, const stock::list < hub_recent >& known ) {

	stock::lines_writer out;
	int32_t kept = 0;

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "recent" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	for ( const hub_recent& one : known ) {

		if ( !one.pinned && kept >= HUB_RECENT_MOST )
			continue;

		stock::lines_word ( out, "project" );
		stock::lines_text ( out, one.path.get ( ), one.path.size ( ) );
		stock::lines_integer ( out, one.opened );

		if ( one.pinned )
			stock::lines_word ( out, "pinned" );

		stock::lines_end ( out );
		kept += one.pinned ? 0 : 1;

	}

	stock::text folder = stock::path_parent ( recent );

	if ( !os::file_is_folder ( folder ) && os::folder_create ( folder ) != os::file_error::NONE )
		return false;

	return os::file_replace ( recent, out.out.get ( ), out.out.size ( ) ) == os::file_error::NONE;

}

bool workshop::hub_remember ( const stock::text& recent, const stock::text& project_path ) {

	return hub_remember_at ( recent, project_path, os::calendar_now ( ) );

}

bool workshop::hub_remember_at ( const stock::text& recent, const stock::text& project_path, int64_t when ) {

	stock::list < hub_recent > known;
	stock::list < hub_recent > ordered;
	hub_recent first;

	hub_read_recent ( recent, known );
	first.path = project_path;
	first.opened = when;

	for ( const hub_recent& one : known )
		if ( one.path == project_path )
			first.pinned = one.pinned;

	ordered.push ( first );

	for ( const hub_recent& one : known )
		if ( !( one.path == project_path ) )
			ordered.push ( one );

	return hub_write_recent ( recent, ordered );

}

bool workshop::hub_pin ( const stock::text& recent, const stock::text& project_path, bool pinned ) {

	stock::list < hub_recent > known;
	bool found = false;

	hub_read_recent ( recent, known );

	for ( hub_recent& one : known ) {

		if ( one.path == project_path ) {

			one.pinned = pinned;
			found = true;

		}

	}

	return found && hub_write_recent ( recent, known );

}

bool workshop::hub_forget ( const stock::text& recent, const stock::text& project_path ) {

	stock::list < hub_recent > known;
	stock::list < hub_recent > kept;

	hub_read_recent ( recent, known );

	for ( const hub_recent& one : known )
		if ( !( one.path == project_path ) )
			kept.push ( one );

	return kept.count ( ) != known.count ( ) && hub_write_recent ( recent, kept );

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

int32_t workshop::hub_group ( int64_t opened, int64_t now, bool pinned ) {

	if ( pinned )
		return 0;

	if ( opened <= 0 )
		return 5;

	int64_t today = now - now % HUB_DAY;

	if ( opened >= today )
		return 1;

	if ( opened >= today - HUB_DAY )
		return 2;

	if ( opened >= today - 7 * HUB_DAY )
		return 3;

	if ( opened >= today - 30 * HUB_DAY )
		return 4;

	return 5;

}

const char* workshop::hub_group_name ( int32_t group ) {

	const char* names [ 6 ] = { "Pinned", "Today", "Yesterday", "This week", "This month", "Older" };

	return group >= 0 && group < 6 ? names [ group ] : "Older";

}

bool workshop::hub_matches ( const hub_entry& entry, const stock::text& words ) {

	return words.empty ( ) || stock::contains_folded ( entry.name.get ( ), words.get ( ) ) || stock::contains_folded ( entry.path.get ( ), words.get ( ) );

}