#include "workshop/phrasing/phrasing.h"
#include "code/build/driver/driver.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::phrasing_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "editor_language",
			.title = "Change the editor's language",
			.description = "Shows the editor's menus, buttons and labels in another language, from a phrase file in sdk/languages beside Lathe or in the languages folder of its settings. Words the file lacks stay English. Leaving the language out goes back to English.",
			.keywords = "language translation locale german french spanish",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = phrasing_use,
			.arguments = {
				{ .name = "language", .tip = "The language's code, such as de or pt-BR" }
			}
		},
		{
			.name = "editor_phrases",
			.title = "Gather untranslated phrases",
			.description = "Starts gathering the editor's words that the chosen language lacks as they are drawn, or, with a file, writes the language's phrases and the gathered ones to it, ready to be translated.",
			.keywords = "language translation missing words",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = phrasing_gather,
			.arguments = {
				{ .name = "out", .tip = "The phrase file to write; left out, gathering starts" }
			}
		}
	};

	actions_rows ( registry, rows );

}

void workshop::phrasing_folders ( stock::list < stock::text >& out ) {

	stock::text folder;

	if ( os::folder_settings ( "Lathe", folder ) == os::file_error::NONE )
		out.push ( stock::path_join ( folder, PHRASING_FOLDER ) );

	if ( code::build_sdk_folder ( folder ) )
		out.push ( stock::path_join ( stock::path_parent ( folder ), PHRASING_FOLDER ) );

}

void workshop::phrasing_languages ( const stock::list < stock::text >& folders, stock::list < gui::language_table >& out ) {

	for ( const stock::text& folder : folders ) {

		stock::list < os::folder_entry > entries;

		if ( os::folder_list ( folder, entries ) != os::file_error::NONE )
			continue;

		for ( const os::folder_entry& one : entries ) {

			gui::phrase_book book;
			stock::text why;
			bool known = false;

			if ( one.folder || !one.name.ends ( PHRASING_EXTENSION ) || !phrasing_open ( stock::path_join ( folder, one.name ), book, why ) )
				continue;

			for ( const gui::language_table& other : out )
				known = known || other.code == book.table.code;

			if ( !known )
				out.push ( stock::move ( book.table ) );

		}

	}

}

bool workshop::phrasing_find ( const stock::list < stock::text >& folders, const char* code, stock::text& out ) {

	stock::text wanted = stock::text ( code ? code : "" );

	if ( wanted.empty ( ) || wanted.find ( "/" ) >= 0 || wanted.find ( "\\" ) >= 0 || wanted.find ( "." ) >= 0 )
		return false;

	for ( const stock::text& folder : folders ) {

		out = stock::path_join ( folder, stock::writer ( ).add ( wanted ).add ( PHRASING_EXTENSION ).take ( ) );

		if ( os::file_exists ( out ) )
			return true;

	}

	return false;

}

bool workshop::phrasing_open ( const stock::text& path, gui::phrase_book& book, stock::text& why ) {

	stock::list < uint8_t > bytes;
	gui::language_table table;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::text ( "the file cannot be read" );

		return false;

	}

	if ( !gui::phrases_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), table, why ) )
		return false;

	book.table = stock::move ( table );
	book.lacking.clear ( );
	book.gathering = false;

	return true;

}

bool workshop::phrasing_pick ( const char* code, gui::phrase_book& book, stock::text& why ) {

	if ( !code || !code [ 0 ] || stock::equal ( code, PHRASING_ENGLISH ) ) {

		book = gui::phrase_book ( );

		return true;

	}

	stock::list < stock::text > folders;
	stock::text path;

	phrasing_folders ( folders );

	if ( !phrasing_find ( folders, code, path ) ) {

		why = stock::writer ( ).add ( "there is no " ).add ( code ).add ( PHRASING_EXTENSION ).add ( " in the languages folder" ).take ( );

		return false;

	}

	stock::text problem;

	if ( phrasing_open ( path, book, problem ) )
		return true;

	why = stock::writer ( ).add ( code ).add ( PHRASING_EXTENSION ).add ( ": " ).add ( problem ).take ( );

	return false;

}

bool workshop::phrasing_use ( action_context& at, const action_values& given, action_result& out ) {

	if ( !phrasing_pick ( given.get ( "language" ), *at.phrases, out.message ) )
		return false;

	const stock::text& name = at.phrases->table.name;

	out.message = stock::writer ( ).add ( "the editor is in " ).add ( name.empty ( ) ? "English" : name.get ( ) ).take ( );

	return true;

}

bool workshop::phrasing_gather ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "out" );

	if ( at.phrases->table.code.empty ( ) ) {

		out.message = stock::text ( "choose a language first" );

		return false;

	}

	if ( !path || !path [ 0 ] ) {

		at.phrases->gathering = true;
		out.message = stock::text ( "gathering the words that have no translation" );

		return true;

	}

	stock::text written = gui::phrases_text ( *at.phrases );

	if ( os::file_replace ( stock::text ( path ), written.get ( ), written.size ( ) ) != os::file_error::NONE ) {

		out.message = stock::text ( "the phrase file cannot be written" );

		return false;

	}

	out.message = stock::writer ( ).number ( at.phrases->table.strings.count ( ) ).add ( " phrases and " ).number ( at.phrases->lacking.count ( ) ).add ( " without a translation written" ).take ( );

	return true;

}