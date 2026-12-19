#include "workshop/labeling/labeling.h"
#include "workshop/actions/actions.h"
#include "workshop/making/making.h"
#include "workshop/browsing/browsing.h"
#include "ship/manifest/manifest.h"
#include "os/files/files/files.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::labeling_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;

	made.journaled = false;
	made.needs = ACTION_NEEDS_PROJECT;
	made.name = stock::text ( "content_label" );
	made.title = stock::text ( "Label file" );
	made.description = stock::text ( "Gives a file of the game labels to find it by, as label: in the Content view's search; no labels takes them all away. Labels are kept in the project's labels.lines." );
	made.keywords = stock::text ( "label tag mark category asset" );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "A file in the game's folder, relative to it or whole", true, nullptr ) );
	made.arguments.push ( actions_argument ( "labels", argument_kind::TEXT, "The labels, split by spaces or commas", false, "" ) );
	made.run = labeling_label;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "content_labels" );
	made.title = stock::text ( "List labels" );
	made.description = stock::text ( "Lists a file's labels, or every label in the game with how many files have it, one a line." );
	made.keywords = stock::text ( "labels tags list" );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "A file whose labels to list; left out, every label", false, "" ) );
	made.run = labeling_list;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "content_search_save" );
	made.title = stock::text ( "Save search" );
	made.description = stock::text ( "Keeps a Content view search under a name, listed under Saved searches beside the folders. Kept in the project's searches.lines." );
	made.keywords = stock::text ( "save search query filter favorite collection" );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The search's name", true, nullptr ) );
	made.arguments.push ( actions_argument ( "query", argument_kind::TEXT, "What to search for, as typed in the Content view", true, nullptr ) );
	made.arguments.push ( actions_argument ( "replace", argument_kind::TRUTH, "true writes over a search of that name", false, "false" ) );
	made.run = searching_save;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "content_search_forget" );
	made.title = stock::text ( "Forget saved search" );
	made.description = stock::text ( "Takes a saved search off the list." );
	made.keywords = stock::text ( "remove delete search query" );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The saved search's name", true, nullptr ) );
	made.run = searching_forget;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "content_searches" );
	made.title = stock::text ( "List saved searches" );
	made.description = stock::text ( "Lists the saved searches, one a line as name, a tab and the query." );
	made.keywords = stock::text ( "saved searches queries list" );
	made.run = searching_list;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "content_search" );
	made.title = stock::text ( "Search content" );
	made.description = stock::text ( "Searches the Content view for a query, or for a saved search by name." );
	made.keywords = stock::text ( "find search query filter assets files" );
	made.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW;
	made.arguments.push ( actions_argument ( "query", argument_kind::TEXT, "What to search for, as typed in the Content view", false, "" ) );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "A saved search to use instead", false, "" ) );
	made.run = searching_use;
	actions_register ( registry, made, why );

}

void workshop::labeling_read ( const stock::text& project_folder, stock::list < file_labels >& out ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;

	out.clear ( );

	if ( os::file_load ( stock::path_join ( project_folder, LABELING_FILE ), bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return;

	if ( stock::lines_count ( document ) < 1 || !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "labels" ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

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

	}

	stock::text file = stock::path_join ( project_folder, LABELING_FILE );

	if ( os::file_replace ( file, out.out.get ( ), out.out.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( file ).get ( ) );

	return false;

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

	if ( stock::lines_count ( document ) < 1 || !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "searches" ) )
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

	why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( file ).get ( ) );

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

	if ( !making_relative ( root, stock::text ( given.get ( "path" ) ? given.get ( "path" ) : "" ), relative ) || !os::file_exists ( stock::path_join ( root, relative ) ) || os::file_is_folder ( stock::path_join ( root, relative ) ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the file must be one in the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	labeling_read ( at.game->folder, all );
	labeling_split ( stock::text ( given.get ( "labels" ) ? given.get ( "labels" ) : "" ), labels );
	labeling_set ( all, relative, labels );

	if ( !labeling_write ( at.game->folder, all, out.message ) )
		return false;

	out.value = labeling_join ( labels );
	out.message = labels.empty ( ) ? stock::text ( stock::writer ( ).add ( relative ).add ( " has no labels" ).get ( ) ) : stock::text ( stock::writer ( ).add ( "labeled " ).add ( relative ).add ( " " ).add ( out.value ).get ( ) );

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
		out.message = stock::text ( stock::writer ( ).number ( found ? found->count ( ) : 0 ).add ( " labels" ).get ( ) );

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
	out.message = stock::text ( stock::writer ( ).number ( names.count ( ) ).add ( names.count ( ) == 1 ? " label" : " labels" ).get ( ) );

	return true;

}

bool workshop::searching_save ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) ? given.get ( "name" ) : "" );
	stock::text query ( given.get ( "query" ) ? given.get ( "query" ) : "" );
	const char* replace = given.get ( "replace" );
	stock::list < saved_search > all;

	if ( name.empty ( ) || query.empty ( ) || name.find ( "\n" ) >= 0 || query.find ( "\n" ) >= 0 ) {

		out.message = stock::text ( "a saved search needs a name and a query, each one line" );

		return false;

	}

	searching_read ( at.game->folder, all );

	int32_t found = searching_find ( all, name );

	if ( found >= 0 && !( replace && stock::text ( replace ) == "true" ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is already a saved search " ).add ( name ).add ( "; replace=true writes over it" ).get ( ) );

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

	out.message = stock::text ( stock::writer ( ).add ( "saved the search " ).add ( name ).get ( ) );

	return true;

}

bool workshop::searching_forget ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < saved_search > all;
	stock::text name ( given.get ( "name" ) ? given.get ( "name" ) : "" );

	searching_read ( at.game->folder, all );

	int32_t found = searching_find ( all, name );

	if ( found < 0 ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no saved search " ).add ( name ).get ( ) );

		return false;

	}

	all.remove ( found );

	if ( !searching_write ( at.game->folder, all, out.message ) )
		return false;

	out.message = stock::text ( stock::writer ( ).add ( "forgot the search " ).add ( name ).get ( ) );

	return true;

}

bool workshop::searching_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < saved_search > all;
	stock::writer lines;

	searching_read ( at.game->folder, all );

	for ( const saved_search& one : all )
		lines.add ( one.name ).letter ( '\t' ).add ( one.query ).letter ( '\n' );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( all.count ( ) ).add ( all.count ( ) == 1 ? " saved search" : " saved searches" ).get ( ) );

	return true;

}

bool workshop::searching_use ( action_context& at, const action_values& given, action_result& out ) {

	stock::text name ( given.get ( "name" ) ? given.get ( "name" ) : "" );
	stock::text query ( given.get ( "query" ) ? given.get ( "query" ) : "" );

	if ( !at.content_search ) {

		out.message = stock::text ( "the Content view is in the editor's window" );

		return false;

	}

	if ( !name.empty ( ) ) {

		stock::list < saved_search > all;

		searching_read ( at.game->folder, all );

		int32_t found = searching_find ( all, name );

		if ( found < 0 ) {

			out.message = stock::text ( stock::writer ( ).add ( "there is no saved search " ).add ( name ).get ( ) );

			return false;

		}

		query = all [ found ].query;

	}

	*at.content_search = query;
	out.value = query;
	out.message = query.empty ( ) ? stock::text ( "showing the folder" ) : stock::text ( stock::writer ( ).add ( "searching for " ).add ( query ).get ( ) );

	return true;

}