#include "workshop/labeling/labeling.h"
#include "workshop/actions/actions.h"
#include "workshop/making/making.h"
#include "workshop/browsing/browsing.h"
#include "content/naming/naming.h"
#include "ship/manifest/manifest.h"
#include "os/files/files/files.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::labeling_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "content_label",
			.title = "Label file",
			.description = "Gives a file of the game labels to find it by, as label: in the Content view's search; no labels takes them all away. Labels are kept in the project's labels.lines.",
			.keywords = "label tag mark category asset",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = labeling_label,
			.arguments = {
				{ .name = "path", .tip = "A file in the game's folder, relative to it or whole", .required = true },
				{ .name = "labels", .tip = "The labels, split by spaces or commas" }
			}
		},
		{
			.name = "content_labels",
			.title = "List labels",
			.description = "Lists a file's labels, or every label in the game with how many files have it, one a line.",
			.keywords = "labels tags list",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = labeling_list,
			.arguments = { { .name = "path", .tip = "A file whose labels to list; left out, every label" } }
		},
		{
			.name = "content_search_save",
			.title = "Save search",
			.description = "Keeps a Content view search under a name, listed under Saved searches beside the folders. Kept in the project's searches.lines.",
			.keywords = "save search query filter favorite collection",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = searching_save,
			.arguments = {
				{ .name = "name", .tip = "The search's name", .required = true },
				{ .name = "query", .tip = "What to search for, as typed in the Content view", .required = true },
				{ .name = "replace", .kind = argument_kind::TRUTH, .tip = "true writes over a search of that name", .fallback = "false" }
			}
		},
		{
			.name = "content_search_forget",
			.title = "Forget saved search",
			.description = "Takes a saved search off the list.",
			.keywords = "remove delete search query",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = searching_forget,
			.arguments = { { .name = "name", .tip = "The saved search's name", .required = true } }
		},
		{
			.name = "content_searches",
			.title = "List saved searches",
			.description = "Lists the saved searches, one a line as name, a tab and the query.",
			.keywords = "saved searches queries list",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = searching_list
		},
		{
			.name = "content_search",
			.title = "Search content",
			.description = "Searches the Content view for a query, or for a saved search by name.",
			.keywords = "find search query filter assets files",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = searching_use,
			.arguments = {
				{ .name = "query", .tip = "What to search for, as typed in the Content view" },
				{ .name = "name", .tip = "A saved search to use instead" }
			}
		}
	};

	actions_rows ( registry, rows );

}

void workshop::labeling_read ( const stock::text& project_folder, stock::list < file_labels >& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;

	out.clear ( );

	if ( os::file_load ( stock::path_join ( project_folder, LABELING_FILE ), bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return;

	if ( !stock::lines_heads ( document, "labels" ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		const stock::lines_token* id = stock::lines_token_at ( document, line, 1 );

		if ( stock::lines_word_is ( document, line, 0, "id" ) && id && id->kind == stock::lines_kind::TEXT && !out.empty ( ) )
			out.back ( ).id = stock::text ( stock::lines_letters ( document, id ), id->text_size );

		if ( !stock::lines_word_is ( document, line, 0, "file" ) )
			continue;

		file_labels made;

		for ( int32_t i = 1; i < stock::lines_tokens ( document, line ); i++ ) {

			const stock::lines_token* token = stock::lines_token_at ( document, line, i );

			if ( !token || token->kind != stock::lines_kind::TEXT )
				continue;

			stock::text words ( stock::lines_letters ( document, token ), token->text_size );

			if ( i == 1 )
				made.path = words;
			else if ( made.labels.count ( ) < LABELING_MOST )
				made.labels.push ( words );

		}

		if ( !made.path.empty ( ) && !made.labels.empty ( ) )
			out.push ( stock::move ( made ) );

	}

}

bool workshop::labeling_write ( const stock::text& project_folder, const stock::list < file_labels >& all, stock::text& why ) {

	stock::lines_writer out;

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "labels" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	for ( const file_labels& one : all ) {

		if ( one.labels.empty ( ) )
			continue;

		stock::lines_word ( out, "file" );
		stock::lines_text ( out, one.path.get ( ), one.path.size ( ) );

		for ( const stock::text& label : one.labels )
			stock::lines_text ( out, label.get ( ), label.size ( ) );

		stock::lines_end ( out );

		if ( one.id.empty ( ) )
			continue;

		stock::lines_word ( out, "id" );
		stock::lines_text ( out, one.id.get ( ), one.id.size ( ) );
		stock::lines_end ( out );

	}

	stock::text file = stock::path_join ( project_folder, LABELING_FILE );

	if ( os::file_replace ( file, out.out.get ( ), out.out.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( file ).take ( );

	return false;

}

bool workshop::labeling_brought ( const stock::text& project_folder, const stock::text& root, const stock::list < content::import_result >& brought, stock::text& why ) {

	stock::list < file_labels > all;
	bool read = false;

	for ( const content::import_result& one : brought ) {

		stock::text relative;

		if ( !one.fine || one.labels.empty ( ) || !stock::path_relative_to ( one.to, root, relative ) )
			continue;

		if ( !read )
			labeling_read ( project_folder, all );

		read = true;

		file_labels made;

		made.path = relative;

		if ( !content::ids_empty ( one.id ) )
			made.id = content::ids_text ( one.id );

		for ( int32_t i = 0; i < one.labels.count ( ) && i < LABELING_MOST; i++ )
			made.labels.push ( one.labels [ i ] );

		labeling_set ( all, relative, stock::list < stock::text > ( ) );
		all.push ( stock::move ( made ) );

	}

	return !read || labeling_write ( project_folder, all, why );

}

int32_t workshop::labeling_follow ( const stock::text& project_folder, const content::asset_database& base ) {

	stock::list < file_labels > all;
	stock::text why;
	int32_t followed = 0;
	bool changed = false;

	labeling_read ( project_folder, all );

	for ( file_labels& one : all ) {

		stock::text id = one.id;
		stock::text now;

		content::naming_look ( &base, one.path, id, now );

		if ( !now.empty ( ) ) {

			one.path = now;
			followed++;

		}

		changed = changed || !now.empty ( ) || !( id == one.id );
		one.id = id;

	}

	return !changed || labeling_write ( project_folder, all, why ) ? followed : 0;

}

const stock::list < stock::text >* workshop::labeling_of ( const stock::list < file_labels >& all, const stock::text& path ) {

	for ( const file_labels& one : all )
		if ( one.path == path )
			return &one.labels;

	return nullptr;

}

void workshop::labeling_set ( stock::list < file_labels >& all, const stock::text& path, const stock::list < stock::text >& labels ) {

	for ( int32_t i = 0; i < all.count ( ); i++ ) {

		if ( !( all [ i ].path == path ) )
			continue;

		if ( labels.empty ( ) )
			all.remove ( i );
		else
			all [ i ].labels = labels;

		return;

	}

	if ( labels.empty ( ) )
		return;

	file_labels made;

	made.path = path;
	made.labels = labels;
	all.push ( stock::move ( made ) );

}

void workshop::labeling_split ( const stock::text& typed, stock::list < stock::text >& out ) {

	int32_t from = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= typed.size ( ); i++ ) {

		if ( i < typed.size ( ) && typed [ i ] != ' ' && typed [ i ] != ',' && typed [ i ] != '\t' )
			continue;

		if ( i > from && out.count ( ) < LABELING_MOST ) {

			stock::text word = typed.part ( from, i - from );
			bool again = false;

			for ( const stock::text& one : out )
				again = again || stock::equal_folded ( one.get ( ), word.get ( ) );

			if ( !again )
				out.push ( word );

		}

		from = i + 1;

	}

}

stock::text workshop::labeling_join ( const stock::list < stock::text >& labels ) {

	stock::writer out;

	for ( int32_t i = 0; i < labels.count ( ); i++ )
		out.add ( i > 0 ? ", " : "" ).add ( labels [ i ] );

	return stock::text ( out.get ( ), out.size ( ) );

}

void workshop::searching_read ( const stock::text& project_folder, stock::list < saved_search >& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;

	out.clear ( );

	if ( os::file_load ( stock::path_join ( project_folder, LABELING_SEARCHES ), bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return;

	if ( !stock::lines_heads ( document, "searches" ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		const stock::lines_token* name = stock::lines_token_at ( document, line, 1 );
		const stock::lines_token* query = stock::lines_token_at ( document, line, 2 );

		if ( !stock::lines_word_is ( document, line, 0, "search" ) || !name || !query || name->kind != stock::lines_kind::TEXT || query->kind != stock::lines_kind::TEXT )
			continue;

		saved_search made;

		made.name = stock::text ( stock::lines_letters ( document, name ), name->text_size );
		made.query = stock::text ( stock::lines_letters ( document, query ), query->text_size );
		out.push ( stock::move ( made ) );

	}

}

bool workshop::searching_write ( const stock::text& project_folder, const stock::list < saved_search >& all, stock::text& why ) {

	stock::lines_writer out;

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "searches" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	for ( const saved_search& one : all ) {

		stock::lines_word ( out, "search" );
		stock::lines_text ( out, one.name.get ( ), one.name.size ( ) );
		stock::lines_text ( out, one.query.get ( ), one.query.size ( ) );
		stock::lines_end ( out );

	}

	stock::text file = stock::path_join ( project_folder, LABELING_SEARCHES );

	if ( os::file_replace ( file, out.out.get ( ), out.out.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( file ).take ( );

	return false;

}

int32_t workshop::searching_find ( const stock::list < saved_search >& all, const stock::text& name ) {

	for ( int32_t i = 0; i < all.count ( ); i++ )
		if ( stock::equal_folded ( all [ i ].name.get ( ), name.get ( ) ) )
			return i;

	return -1;

}

bool workshop::labeling_label ( action_context& at, const action_values& given, action_result& out ) {

	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	stock::list < file_labels > all;
	stock::list < stock::text > labels;

	if ( !making_relative ( root, stock::text ( given.get ( "path" ) ), relative ) || !os::file_exists ( stock::path_join ( root, relative ) ) || os::file_is_folder ( stock::path_join ( root, relative ) ) ) {

		out.message = stock::writer ( ).add ( "the file must be one in the game's folder, " ).add ( root ).take ( );

		return false;

	}

	labeling_read ( at.game->folder, all );
	labeling_split ( stock::text ( given.get ( "labels" ) ), labels );
	labeling_set ( all, relative, labels );

	content::sidecar side;
	stock::text unread;

	if ( !labels.empty ( ) && content::sidecars_load ( stock::path_join ( root, relative ), side, unread ) )
		for ( file_labels& one : all )
			if ( one.path == relative )
				one.id = content::ids_text ( side.id );

	if ( !labeling_write ( at.game->folder, all, out.message ) )
		return false;

	out.value = labeling_join ( labels );
	out.message = labels.empty ( ) ? stock::writer ( ).add ( relative ).add ( " has no labels" ).take ( ) : stock::writer ( ).add ( "labeled " ).add ( relative ).add ( " " ).add ( out.value ).take ( );

	return true;

}

bool workshop::labeling_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < file_labels > all;
	stock::list < stock::text > names;
	stock::list < int32_t > counts;
	stock::writer lines;
	const char* path = given.get ( "path" );

	labeling_read ( at.game->folder, all );

	if ( path && path [ 0 ] ) {

		stock::text relative;
		const stock::list < stock::text >* found = making_relative ( browsing_root ( *at.game ), stock::text ( path ), relative ) ? labeling_of ( all, relative ) : nullptr;

		out.value = found ? labeling_join ( *found ) : stock::text ( );
		out.message = stock::writer ( ).number ( found ? found->count ( ) : 0 ).add ( " labels" ).take ( );

		return true;

	}

	for ( const file_labels& one : all ) {

		for ( const stock::text& label : one.labels ) {

			int32_t place = -1;

			for ( int32_t i = 0; i < names.count ( ) && place < 0; i++ )
				if ( stock::equal_folded ( names [ i ].get ( ), label.get ( ) ) )
					place = i;

			if ( place < 0 ) {

				names.push ( label );
				counts.push ( 1 );

			} else {

				counts [ place ]++;

			}

		}

	}

	for ( int32_t i = 0; i < names.count ( ); i++ )
		lines.add ( names [ i ] ).letter ( '\t' ).number ( counts [ i ] ).letter ( '\n' );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::writer ( ).number ( names.count ( ) ).add ( names.count ( ) == 1 ? " label" : " labels" ).take ( );

	return true;

}

bool workshop::searching_save ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) );
	stock::text query ( given.get ( "query" ) );
	const char* replace = given.get ( "replace" );
	stock::list < saved_search > all;

	if ( name.empty ( ) || query.empty ( ) || name.find ( "\n" ) >= 0 || query.find ( "\n" ) >= 0 ) {

		out.message = stock::text ( "a saved search needs a name and a query, each one line" );

		return false;

	}

	searching_read ( at.game->folder, all );

	int32_t found = searching_find ( all, name );

	if ( found >= 0 && !( replace && stock::text ( replace ) == "true" ) ) {

		out.message = stock::writer ( ).add ( "there is already a saved search " ).add ( name ).add ( "; replace=true writes over it" ).take ( );

		return false;

	}

	saved_search made;

	made.name = name;
	made.query = query;

	if ( found >= 0 )
		all [ found ] = made;
	else
		all.push ( made );

	if ( !searching_write ( at.game->folder, all, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "saved the search " ).add ( name ).take ( );

	return true;

}

bool workshop::searching_forget ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < saved_search > all;
	stock::text name ( given.get ( "name" ) );

	searching_read ( at.game->folder, all );

	int32_t found = searching_find ( all, name );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "there is no saved search " ).add ( name ).take ( );

		return false;

	}

	all.remove ( found );

	if ( !searching_write ( at.game->folder, all, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "forgot the search " ).add ( name ).take ( );

	return true;

}

bool workshop::searching_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < saved_search > all;
	stock::writer lines;

	searching_read ( at.game->folder, all );

	for ( const saved_search& one : all )
		lines.add ( one.name ).letter ( '\t' ).add ( one.query ).letter ( '\n' );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::writer ( ).number ( all.count ( ) ).add ( all.count ( ) == 1 ? " saved search" : " saved searches" ).take ( );

	return true;

}

bool workshop::searching_use ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) );
	stock::text query ( given.get ( "query" ) );

	if ( !name.empty ( ) ) {

		stock::list < saved_search > all;

		searching_read ( at.game->folder, all );

		int32_t found = searching_find ( all, name );

		if ( found < 0 ) {

			out.message = stock::writer ( ).add ( "there is no saved search " ).add ( name ).take ( );

			return false;

		}

		query = all [ found ].query;

	}

	*at.content_search = query;
	out.value = query;
	out.message = query.empty ( ) ? stock::text ( "showing the folder" ) : stock::writer ( ).add ( "searching for " ).add ( query ).take ( );

	return true;

}