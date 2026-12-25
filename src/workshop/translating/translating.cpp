#include "workshop/translating/translating.h"
#include "workshop/project/project.h"
#include "workshop/revising/revising.h"
#include "gui/languages/customs/writing/writing.h"
#include "gui/languages/plurals/plurals.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/interface/interface.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::translating_register ( action_registry& registry ) {

	const argument_row language = { .name = "language", .tip = "The language, by its code, such as fr or pt-BR", .required = true };
	const argument_row key = { .name = "key", .tip = "The text's key, such as menu.resume", .required = true };

	const action_row rows [ ] = {

		{
			.name = "strings_set",
			.title = "Set a text",
			.description = "Changes what a text says in one language, or adds it there. A running game shows the change at once.",
			.keywords = "language translation localization string text plural",
			.needs = ACTION_NEEDS_PROJECT,
			.run = translating_set,
			.arguments = {
				language,
				key,
				{ .name = "text", .tip = "What it says; empty takes it out of this language, so the project's own language is shown", .fallback = "" },
				{ .name = "form", .tip = "The form of a text that changes with a count; empty for a text that does not", .fallback = "", .choices = "zero,one,two,few,many,other" }
			}
		},

		{
			.name = "strings_remove",
			.title = "Remove a text",
			.description = "Takes a text out of every language.",
			.keywords = "language translation localization string text delete",
			.needs = ACTION_NEEDS_PROJECT,
			.run = translating_remove,
			.arguments = { key }
		},

		{
			.name = "strings_language_add",
			.title = "Add a language",
			.description = "Makes the string table of a language the game does not have yet.",
			.keywords = "language translation localization locale new",
			.needs = ACTION_NEEDS_PROJECT,
			.run = translating_add,
			.arguments = {
				language,
				{ .name = "name", .tip = "The language's name in that language, such as Deutsch", .required = true }
			}
		},

		{
			.name = "strings_list",
			.title = "List languages",
			.description = "Gives each language with how many texts it has, how many it lacks and how many use other arguments than the project's language.",
			.keywords = "language translation localization missing progress",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = translating_list
		}

	};

	actions_rows ( registry, rows );

}

bool workshop::translating_folder ( const action_context& at, stock::text& out, stock::text& why ) {

	if ( at.game && !at.game->strings.empty ( ) ) {

		out = project_path ( *at.game, at.game->strings );

		return true;

	}

	why = stock::text ( "the project names no folder for its string tables; set strings in its settings" );

	return false;

}

uint64_t workshop::translating_stamp ( const stock::text& folder ) {

	stock::list < os::folder_entry > found;
	stock::list < stock::text > paths;

	if ( folder.empty ( ) || os::folder_list ( folder, found ) != os::file_error::NONE )
		return 0;

	for ( const os::folder_entry& entry : found )
		if ( !entry.folder && play::interface_strings_file ( entry.name ) )
			paths.push ( stock::path_join ( folder, entry.name ) );

	return play::interface_files_stamp ( paths );

}

void workshop::translating_look ( language_sheet& sheet, const stock::text& folder, const stock::text& main ) {

	uint64_t stamp = translating_stamp ( folder );

	if ( sheet.folder == folder && sheet.main == main && sheet.stamp == stamp )
		return;

	translating_read ( folder, main, sheet );
	sheet.stamp = stamp;

}

void workshop::translating_read ( const stock::text& folder, const stock::text& main, language_sheet& out ) {

	stock::list < os::folder_entry > found;

	out.folder = folder;
	out.main = main;
	out.files.clear ( );
	out.keys.clear ( );

	if ( folder.empty ( ) || os::folder_list ( folder, found ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& entry : found ) {

		language_file one;
		stock::text words;

		if ( entry.folder || !play::interface_strings_file ( entry.name ) )
			continue;

		one.path = stock::path_join ( folder, entry.name );

		if ( !revising_load ( one.path, words ) )
			one.problem = stock::text ( "it cannot be read" );
		else
			gui::strings_read ( words.get ( ), words.size ( ), one.table, one.problem );

		if ( one.problem.empty ( ) && translating_file ( out, one.table.code.get ( ) ) >= 0 )
			one.problem = stock::writer ( ).add ( "another file holds " ).add ( one.table.code ).add ( " already" ).take ( );

		for ( const gui::language_string& each : one.table.strings )
			out.keys.push ( each.key );

		out.files.push ( stock::move ( one ) );

	}

	stock::sort_stable ( out.files, [ & ] ( const language_file& a, const language_file& b ) {

		bool first = a.problem.empty ( ) && a.table.code == main;
		bool second = b.problem.empty ( ) && b.table.code == main;

		return first != second ? first : a.path < b.path;

	} );

	stock::sort_stable ( out.keys, [ ] ( const stock::text& a, const stock::text& b ) {

		return a < b;

	} );

	int32_t kept = 0;

	for ( int32_t i = 0; i < out.keys.count ( ); i++ ) {

		if ( i > 0 && out.keys [ i ] == out.keys [ kept - 1 ] )
			continue;

		if ( i != kept )
			out.keys [ kept ] = out.keys [ i ];

		kept++;

	}

	while ( out.keys.count ( ) > kept )
		out.keys.pop ( );

}

int32_t workshop::translating_file ( const language_sheet& sheet, const char* code ) {

	for ( int32_t i = 0; code && i < sheet.files.count ( ); i++ )
		if ( sheet.files [ i ].problem.empty ( ) && stock::equal_folded ( sheet.files [ i ].table.code.get ( ), code ) )
			return i;

	return -1;

}

const gui::language_string* workshop::translating_find ( const language_file& file, const stock::text& key ) {

	int32_t found = gui::strings_find ( file.table, key.get ( ) );

	return found == STRINGS_NONE ? nullptr : &file.table.strings [ found ];

}

int32_t workshop::translating_gaps ( const language_sheet& sheet, const language_file& file ) {

	return sheet.keys.count ( ) - file.table.strings.count ( );

}

bool workshop::translating_gap ( const language_sheet& sheet, const stock::text& key ) {

	for ( const language_file& file : sheet.files )
		if ( file.problem.empty ( ) && ( !translating_find ( file, key ) || translating_differs ( sheet, file, key ) ) )
			return true;

	return false;

}

uint32_t workshop::translating_places ( const gui::language_string& one ) {

	uint32_t places = 0;

	for ( const stock::text& form : one.forms ) {

		for ( int32_t i = 0; i + 1 < form.size ( ); i++ ) {

			if ( form [ i ] != '{' )
				continue;

			if ( form [ i + 1 ] == '{' ) {

				i++;

				continue;

			}

			gui::custom_place place;

			if ( gui::customs_place ( form.get ( ), form.size ( ), i, place ) )
				places |= 1u << place.which;

		}

	}

	return places;

}

bool workshop::translating_differs ( const language_sheet& sheet, const language_file& file, const stock::text& key ) {

	int32_t main = translating_file ( sheet, sheet.main.get ( ) );

	if ( main < 0 || &sheet.files [ main ] == &file )
		return false;

	const gui::language_string* own = translating_find ( sheet.files [ main ], key );
	const gui::language_string* other = translating_find ( file, key );

	return own && other && translating_places ( *own ) != translating_places ( *other );

}

bool workshop::translating_key ( const stock::text& key, stock::text& why ) {

	bool fine = !key.empty ( ) && key.size ( ) <= TRANSLATING_KEY_MOST;

	for ( int32_t i = 0; fine && i < key.size ( ); i++ )
		fine = stock::lines_word_letter ( key [ i ], i == 0 );

	if ( !fine )
		why = stock::writer ( ).add ( "\"" ).add ( key ).add ( "\" cannot be a key; a key is a word like menu.resume" ).take ( );

	return fine;

}

int32_t workshop::translating_at ( const stock::text& words, const stock::text& key ) {

	stock::lines_document document;

	if ( !stock::lines_read ( words.get ( ), words.size ( ), document ) )
		return 0;

	for ( int32_t i = 1; i < stock::lines_count ( document ); i++ ) {

		bool text = stock::lines_word_is ( document, i, 0, "string" ) || stock::lines_word_is ( document, i, 0, "plural" );

		if ( text && stock::lines_word_is ( document, i, 1, key.get ( ) ) )
			return document.lines [ i ].number;

	}

	return 0;

}

stock::text workshop::translating_line ( const gui::language_string& one ) {

	stock::lines_writer out;

	stock::lines_word ( out, one.counted ? "plural" : "string" );
	stock::lines_word ( out, one.key.get ( ) );

	for ( int32_t i = 0; i < PLURALS_FORMS; i++ ) {

		if ( i != PLURALS_OTHER && ( !one.counted || one.forms [ i ].empty ( ) ) )
			continue;

		if ( one.counted )
			stock::lines_word ( out, gui::plurals_name ( i ) );

		stock::lines_text ( out, one.forms [ i ].get ( ), one.forms [ i ].size ( ) );

	}

	return out.out.take ( );

}

stock::text workshop::translating_put ( const stock::text& words, const stock::text& key, const stock::text& line ) {

	int32_t number = translating_at ( words, key );
	stock::writer out;

	if ( number == 0 ) {

		out.add ( words );

		if ( line.empty ( ) )
			return out.take ( );

		if ( !words.empty ( ) && !words.ends ( "\n" ) )
			out.letter ( '\n' );

		return out.add ( line ).letter ( '\n' ).take ( );

	}

	int32_t from = 0;

	for ( int32_t i = 1; i < number; i++ )
		from = words.find ( "\n", from ) + 1;

	int32_t end = words.find ( "\n", from );
	int32_t next = end < 0 ? words.size ( ) : end + 1;
	int32_t stop = end < 0 ? words.size ( ) : end;

	if ( stop > from && words [ stop - 1 ] == '\r' )
		stop--;

	out.add ( words.part ( 0, from ) );

	if ( !line.empty ( ) )
		out.add ( line ).add ( words.part ( stop, next - stop ) );

	return out.add ( words.part ( next, words.size ( ) - next ) ).take ( );

}

bool workshop::translating_store ( action_context& at, const language_file& file, const stock::text& key, const stock::text& line, stock::text& why ) {

	stock::text words;

	if ( revising_load ( file.path, words ) )
		return revising_store ( at, file.path, translating_put ( words, key, line ), "Change a text", why );

	why = stock::writer ( ).add ( stock::path_name ( file.path ) ).add ( " cannot be read" ).take ( );

	return false;

}

bool workshop::translating_open ( const action_context& at, language_sheet& out, stock::text& why ) {

	stock::text folder;

	if ( !translating_folder ( at, folder, why ) )
		return false;

	translating_read ( folder, at.game->language, out );

	return true;

}

bool workshop::translating_fine ( const language_sheet& sheet, stock::text& why ) {

	for ( const language_file& file : sheet.files ) {

		if ( file.problem.empty ( ) )
			continue;

		why = stock::writer ( ).add ( stock::path_name ( file.path ) ).add ( ", " ).add ( file.problem ).take ( );

		return false;

	}

	return true;

}

bool workshop::translating_set ( action_context& at, const action_values& given, action_result& out ) {

	stock::text key ( given.get ( "key" ) );
	stock::text words ( given.get ( "text" ) );
	stock::text form ( given.get ( "form" ) );
	language_sheet sheet;
	gui::language_string made;

	if ( !translating_key ( key, out.message ) || !translating_open ( at, sheet, out.message ) )
		return false;

	int32_t place = translating_file ( sheet, given.get ( "language" ) );

	if ( place < 0 ) {

		out.message = stock::writer ( ).add ( "the game has no string table for " ).add ( given.get ( "language" ) ).take ( );

		return false;

	}

	const language_file& file = sheet.files [ place ];
	const gui::language_string* before = translating_find ( file, key );
	int32_t which = form.empty ( ) ? PLURALS_OTHER : gui::plurals_named ( form.get ( ) );

	if ( before )
		made = *before;

	made.key = key;
	made.counted = made.counted || !form.empty ( );
	made.forms [ which ] = words;

	if ( made.forms [ PLURALS_OTHER ].empty ( ) && which != PLURALS_OTHER )
		made.forms [ PLURALS_OTHER ] = words;

	bool gone = words.empty ( ) && which == PLURALS_OTHER;

	if ( !translating_store ( at, file, key, gone ? stock::text ( ) : translating_line ( made ), out.message ) )
		return false;

	out.message = stock::writer ( ).add ( gone ? "took " : "set " ).add ( key ).add ( gone ? " out of " : " in " ).add ( file.table.name ).take ( );

	return true;

}

bool workshop::translating_remove ( action_context& at, const action_values& given, action_result& out ) {

	stock::text key ( given.get ( "key" ) );
	language_sheet sheet;

	if ( !translating_open ( at, sheet, out.message ) || !translating_fine ( sheet, out.message ) )
		return false;

	if ( sheet.keys.find ( key ) < 0 ) {

		out.message = stock::writer ( ).add ( "no language has a text named " ).add ( key ).take ( );

		return false;

	}

	for ( const language_file& file : sheet.files )
		if ( translating_find ( file, key ) && !translating_store ( at, file, key, stock::text ( ), out.message ) )
			return false;

	out.message = stock::writer ( ).add ( "removed " ).add ( key ).take ( );

	return true;

}

bool workshop::translating_add ( action_context& at, const action_values& given, action_result& out ) {

	stock::text code ( given.get ( "language" ) );
	stock::text name ( given.get ( "name" ) );
	language_sheet sheet;
	stock::lines_writer made;

	if ( !translating_key ( code, out.message ) ) {

		out.message = stock::writer ( ).add ( "\"" ).add ( code ).add ( "\" is no language code; one looks like fr or pt-BR" ).take ( );

		return false;

	}

	if ( !translating_open ( at, sheet, out.message ) )
		return false;

	stock::text path = stock::path_join ( sheet.folder, stock::writer ( ).add ( code ).add ( TRANSLATING_ENDING ).take ( ) );
	bool plain = code.find ( "/" ) < 0 && code.find ( ":" ) < 0 && code.find ( "." ) < 0;

	if ( !plain || translating_file ( sheet, code.get ( ) ) >= 0 || os::file_exists ( path ) ) {

		out.message = stock::writer ( ).add ( code ).add ( plain ? " has a string table already" : " is no language code; one looks like fr or pt-BR" ).take ( );

		return false;

	}

	if ( !os::folder_ready ( sheet.folder ) ) {

		out.message = stock::writer ( ).add ( "cannot make the folder " ).add ( sheet.folder ).take ( );

		return false;

	}

	stock::lines_word ( made, "lathe" );
	stock::lines_word ( made, "strings" );
	stock::lines_integer ( made, STRINGS_VERSION );
	stock::lines_end ( made );
	stock::lines_word ( made, "language" );
	stock::lines_word ( made, code.get ( ) );
	stock::lines_text ( made, name.get ( ), name.size ( ) );
	stock::lines_end ( made );

	if ( !revising_store ( at, path, made.out.take ( ), "Add a language", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "added " ).add ( name ).take ( );

	return true;

}

bool workshop::translating_list ( action_context& at, const action_values&, action_result& out ) {

	language_sheet sheet;
	stock::writer lines;

	if ( !translating_open ( at, sheet, out.message ) )
		return false;

	for ( const language_file& file : sheet.files ) {

		int32_t differs = 0;

		if ( !file.problem.empty ( ) ) {

			lines.add ( stock::path_name ( file.path ) ).letter ( '\t' ).add ( file.problem ).letter ( '\n' );

			continue;

		}

		for ( const stock::text& key : sheet.keys )
			differs += translating_differs ( sheet, file, key ) ? 1 : 0;

		lines.add ( file.table.code ).letter ( '\t' ).add ( file.table.name ).letter ( '\t' );
		lines.number ( file.table.strings.count ( ) ).add ( " texts\t" );
		lines.number ( translating_gaps ( sheet, file ) ).add ( " missing\t" );
		lines.number ( differs ).add ( " with other arguments\n" );

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( sheet.files.count ( ) ).add ( sheet.files.count ( ) == 1 ? " language, " : " languages, " ).number ( sheet.keys.count ( ) ).add ( sheet.keys.count ( ) == 1 ? " text" : " texts" ).take ( );

	return true;

}