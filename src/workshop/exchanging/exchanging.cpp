#include "workshop/exchanging/exchanging.h"
#include "workshop/browsing/browsing.h"
#include "workshop/project/project.h"
#include "workshop/revising/revising.h"
#include "gui/languages/trading/sheets/sheets.h"
#include "gui/languages/trading/xliff/xliff.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::exchanging_register ( action_registry& registry ) {

	const argument_row path = { .name = "path", .tip = "A .po, .xliff, .xlf or .csv file, named from the game's folder or from anywhere", .required = true };

	const action_row rows [ ] = {

		{
			.name = "strings_export",
			.title = "Export texts",
			.description = "Writes the game's texts to a file for a translator: one language beside the project's own as .po or .xliff, or every language as a .csv sheet.",
			.keywords = "language translation localization po xliff csv gettext translator",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = exchanging_export,
			.arguments = { path, { .name = "language", .tip = "The language to translate to, by its code; a .csv sheet holds them all", .fallback = "" } }
		},

		{
			.name = "strings_import",
			.title = "Import texts",
			.description = "Takes the texts of a file a translator worked on into the game's string tables. Texts the game does not have are left out and counted.",
			.keywords = "language translation localization po xliff csv gettext translator",
			.needs = ACTION_NEEDS_PROJECT,
			.run = exchanging_import,
			.arguments = { path, { .name = "language", .tip = "The language the file is in, for a file that does not say", .fallback = "" } }
		}

	};

	actions_rows ( registry, rows );

}

workshop::exchange_kind workshop::exchanging_kind ( const stock::text& path ) {

	if ( path.ends ( ".po" ) || path.ends ( ".pot" ) )
		return exchange_kind::PO;

	if ( path.ends ( ".xliff" ) || path.ends ( ".xlf" ) )
		return exchange_kind::XLIFF;

	return path.ends ( ".csv" ) ? exchange_kind::SHEET : exchange_kind::NONE;

}

stock::text workshop::exchanging_place ( const action_context& at, const char* named ) {

	stock::text path ( named );

	return stock::path_normalize ( stock::path_is_absolute ( path ) ? path : stock::path_join ( browsing_root ( *at.game ), path ) );

}

bool workshop::exchanging_export ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = exchanging_place ( at, given.get ( "path" ) );
	stock::text code ( given.get ( "language" ) );
	exchange_kind kind = exchanging_kind ( path );
	language_sheet sheet;
	stock::writer made;

	if ( kind == exchange_kind::NONE ) {

		out.message = stock::text ( "texts are exported to a .po, .xliff, .xlf or .csv file" );

		return false;

	}

	if ( !translating_open ( at, sheet, out.message ) || !translating_fine ( sheet, out.message ) )
		return false;

	int32_t from = translating_file ( sheet, sheet.main.get ( ) );
	int32_t to = translating_file ( sheet, code.get ( ) );

	if ( from < 0 ) {

		out.message = stock::writer ( ).add ( "there is no string table for " ).add ( sheet.main ).add ( ", the project's own language" ).take ( );

		return false;

	}

	if ( kind != exchange_kind::SHEET && ( to < 0 || to == from ) ) {

		out.message = stock::text ( to < 0 ? "name a language the game has a string table for" : "name the language to translate to, not the project's own" );

		return false;

	}

	if ( kind == exchange_kind::SHEET ) {

		stock::list < const gui::language_table* > tables;

		for ( const language_file& file : sheet.files )
			tables.push ( &file.table );

		gui::sheets_write ( tables, sheet.keys, made );

	} else if ( kind == exchange_kind::PO ) {

		gui::po_write ( sheet.files [ from ].table, sheet.files [ to ].table, made );

	} else {

		gui::xliff_write ( sheet.files [ from ].table, sheet.files [ to ].table, made );

	}

	os::folder_ready ( stock::path_parent ( path ) );

	os::file_error wrote = os::file_replace ( path, made.get ( ), made.size ( ) );

	if ( wrote != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( path ).add ( ": " ).add ( os::file_error_name ( wrote ) ).take ( );

		return false;

	}

	out.message = stock::writer ( ).add ( "wrote " ).number ( sheet.files [ from ].table.strings.count ( ) ).add ( " texts to " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}

bool workshop::exchanging_import ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = exchanging_place ( at, given.get ( "path" ) );
	stock::text code ( given.get ( "language" ) );
	exchange_kind kind = exchanging_kind ( path );
	stock::list < gui::trade_file > files;
	language_sheet sheet;
	exchange_count count;
	stock::text words;
	stock::text why;

	if ( kind == exchange_kind::NONE ) {

		out.message = stock::text ( "texts are imported from a .po, .xliff, .xlf or .csv file" );

		return false;

	}

	if ( !translating_open ( at, sheet, out.message ) || !translating_fine ( sheet, out.message ) )
		return false;

	if ( !revising_load ( path, words ) )
		why = stock::text ( "it cannot be read" );
	else
		exchanging_read ( kind, words, files, why );

	if ( !why.empty ( ) ) {

		out.message = stock::writer ( ).add ( stock::path_name ( path ) ).add ( ", " ).add ( why ).take ( );

		return false;

	}

	for ( gui::trade_file& file : files ) {

		if ( !code.empty ( ) && kind != exchange_kind::SHEET )
			file.code = code;

		if ( !exchanging_take ( at, sheet, file, count, out.message ) )
			return false;

	}

	stock::writer said;

	said.add ( "changed " ).number ( count.changed ).add ( count.changed == 1 ? " text" : " texts" );

	if ( count.unknown > 0 )
		said.add ( "; left out " ).number ( count.unknown ).add ( " the game does not have" );

	out.message = said.take ( );

	return true;

}

bool workshop::exchanging_read ( exchange_kind kind, const stock::text& words, stock::list < gui::trade_file >& out, stock::text& why ) {

	if ( kind == exchange_kind::SHEET )
		return gui::sheets_read ( words.get ( ), words.size ( ), out, why );

	gui::trade_file one;
	bool fine = kind == exchange_kind::PO ? gui::po_read ( words.get ( ), words.size ( ), one, why ) : gui::xliff_read ( words.get ( ), words.size ( ), one, why );

	if ( fine )
		out.push ( stock::move ( one ) );

	return fine;

}

bool workshop::exchanging_take ( action_context& at, const language_sheet& sheet, gui::trade_file& from, exchange_count& count, stock::text& why ) {

	int32_t place = translating_file ( sheet, from.code.get ( ) );
	gui::language_table changed;
	stock::text words;

	if ( place < 0 ) {

		if ( from.code.empty ( ) )
			why = stock::text ( "the file does not say its language; name it" );
		else
			why = stock::writer ( ).add ( "the game has no string table for " ).add ( from.code ).add ( "; add the language first" ).take ( );

		return false;

	}

	const language_file& file = sheet.files [ place ];

	for ( gui::trade_unit& one : from.units ) {

		exchanging_key ( sheet, one );

		if ( one.said.key.empty ( ) || sheet.keys.find ( one.said.key ) < 0 ) {

			count.unknown++;

			continue;

		}

		const gui::language_string* own = translating_find ( file, one.said.key );

		exchanging_fill ( own, one.said );

		if ( own && exchanging_same ( *own, one.said ) )
			continue;

		changed.strings.push ( one.said );
		count.changed++;

	}

	if ( changed.strings.empty ( ) )
		return true;

	gui::strings_sort ( changed );

	if ( !revising_load ( file.path, words ) ) {

		why = stock::writer ( ).add ( stock::path_name ( file.path ) ).add ( " cannot be read" ).take ( );

		return false;

	}

	return revising_store ( at, file.path, exchanging_merge ( words, changed ), "Import texts", why );

}

void workshop::exchanging_key ( const language_sheet& sheet, gui::trade_unit& one ) {

	int32_t main = one.said.key.empty ( ) ? translating_file ( sheet, sheet.main.get ( ) ) : -1;

	if ( main < 0 || one.source.empty ( ) )
		return;

	for ( const gui::language_string& each : sheet.files [ main ].table.strings )
		if ( each.forms [ PLURALS_OTHER ] == one.source || ( each.counted && each.forms [ PLURALS_ONE ] == one.source ) )
			one.said.key = each.key;

}

void workshop::exchanging_fill ( const gui::language_string* own, gui::language_string& said ) {

	if ( !said.counted )
		return;

	for ( int32_t i = 0; own && own->counted && i < PLURALS_FORMS; i++ )
		if ( said.forms [ i ].empty ( ) )
			said.forms [ i ] = own->forms [ i ];

	for ( int32_t i = PLURALS_FORMS - 1; i >= 0 && said.forms [ PLURALS_OTHER ].empty ( ); i-- )
		said.forms [ PLURALS_OTHER ] = said.forms [ i ];

}

bool workshop::exchanging_same ( const gui::language_string& a, const gui::language_string& b ) {

	bool same = a.counted == b.counted;

	for ( int32_t i = 0; same && i < PLURALS_FORMS; i++ )
		same = a.forms [ i ] == b.forms [ i ] || ( i != PLURALS_OTHER && !a.counted );

	return same;

}

stock::text workshop::exchanging_merge ( const stock::text& words, const gui::language_table& changed ) {

	stock::lines_document document;
	stock::list < bool > used;
	stock::writer out;
	int32_t line = 1;
	int32_t next = 0;

	stock::lines_read ( words.get ( ), words.size ( ), document );
	used.resize ( changed.strings.count ( ) );

	for ( bool& one : used )
		one = false;

	for ( int32_t from = 0; from < words.size ( ); line++ ) {

		int32_t end = words.find ( "\n", from );
		int32_t after = end < 0 ? words.size ( ) : end + 1;
		int32_t stop = end < 0 ? words.size ( ) : end;
		int32_t found = STRINGS_NONE;

		while ( next < document.lines.count ( ) && document.lines [ next ].number < line )
			next++;

		bool own = next < document.lines.count ( ) && document.lines [ next ].number == line;

		if ( own && ( stock::lines_word_is ( document, next, 0, "string" ) || stock::lines_word_is ( document, next, 0, "plural" ) ) )
			found = gui::strings_find ( changed, stock::lines_letters ( document, stock::lines_token_at ( document, next, 1 ) ) );

		if ( stop > from && words [ stop - 1 ] == '\r' )
			stop--;

		if ( found == STRINGS_NONE ) {

			out.add ( words.get ( ) + from, after - from );

		} else {

			out.add ( translating_line ( changed.strings [ found ] ) ).add ( words.get ( ) + stop, after - stop );
			used [ found ] = true;

		}

		from = after;

	}

	if ( !words.empty ( ) && !words.ends ( "\n" ) )
		out.letter ( '\n' );

	for ( int32_t i = 0; i < changed.strings.count ( ); i++ )
		if ( !used [ i ] )
			out.add ( translating_line ( changed.strings [ i ] ) ).letter ( '\n' );

	return out.take ( );

}