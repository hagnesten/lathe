#include "tests/phrases_tests/phrases_tests.h"
#include "tests/build_tests/build_tests.h"
#include "code/build/driver/driver.h"
#include "gui/languages/phrases/phrases.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "workshop/phrasing/phrasing.h"

void tests::phrases_read_and_write ( check& report ) {

	const char* good = "lathe phrases 1\nlanguage de \"Deutsch\"\nphrase \"Save\" \"Speichern\"\nphrase \"Open scene\" \"Szene \xC3\xB6" "ffnen\"\n";
	gui::phrase_book book;
	stock::text why;

	bool fine = gui::phrases_read ( good, stock::length ( good ), book.table, why );

	if ( !report.expect ( fine, why.get ( ) ) )
		return;

	report.expect ( book.table.code == "de" && book.table.name == "Deutsch" && book.table.strings.count ( ) == 2, "the language and both phrases are read" );
	report.expect ( stock::equal ( gui::phrases_say ( &book, "Save" ), "Speichern" ), "a known phrase is translated" );
	report.expect ( stock::equal ( gui::phrases_say ( &book, "Quit" ), "Quit" ), "an unknown one stays English" );
	report.expect ( stock::equal ( gui::phrases_say ( nullptr, "Save" ), "Save" ), "without a book all stays English" );

	stock::text written = gui::phrases_text ( book );
	gui::phrase_book again;

	fine = gui::phrases_read ( written.get ( ), written.size ( ), again.table, why );
	report.expect ( fine && gui::phrases_text ( again ) == written, "written and read again it is the same" );

}

void tests::phrases_name_what_is_wrong ( check& report ) {

	const char* const bad [ 6 ] = {
		"lathe strings 1\n",
		"lathe phrases 1\nphrase \"Save\" \"Speichern\"\n",
		"lathe phrases 1\nlanguage de \"Deutsch\"\nphrase save \"Speichern\"\n",
		"lathe phrases 1\nlanguage de \"Deutsch\"\nphrase \"Save\"\n",
		"lathe phrases 1\nlanguage de \"Deutsch\"\nlanguage fr \"Fran\"\n",
		"lathe phrases 1\nlanguage de \"Deutsch\"\nphrase \"Save\" \"A\"\nphrase \"Save\" \"B\"\n"
	};

	for ( const char* one : bad ) {

		gui::language_table table;
		stock::text why;

		bool fine = gui::phrases_read ( one, stock::length ( one ), table, why );

		report.expect ( !fine && !why.empty ( ), one );

	}

}

void tests::phrases_change_words_and_not_ids ( check& report ) {

	const char* good = "lathe phrases 1\nlanguage de \"Deutsch\"\nphrase \"Save\" \"Speichern\"\n";
	gui::phrase_book book;
	gui::context ui;
	gui::theme look = gui::style_dark ( );
	gui::pointer_state pointer;
	stock::text why;

	if ( !report.expect ( gui::phrases_read ( good, stock::length ( good ), book.table, why ), why.get ( ) ) )
		return;

	uint64_t ids [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		ui.phrases = i == 1 ? &book : nullptr;
		gui::nodes_begin ( ui, look, nullptr, 400.0f, 300.0f, pointer );
		gui::button ( ui, "Save" );
		ids [ i ] = ui.nodes.back ( ).id;
		report.expect ( ui.nodes.back ( ).words == ( i == 1 ? "Speichern" : "Save" ), "the button shows its words" );
		gui::label ( ui, "42 %" );
		report.expect ( ui.nodes.back ( ).words == "42 %", "numbers stay" );
		gui::label_name ( ui, "Save" );
		report.expect ( ui.nodes.back ( ).words == "Save", "a name someone gave stays as it is" );
		gui::label ( ui, gui::floating_wrap ( ui, stock::text ( "Save" ), 300.0f ).get ( ) );
		report.expect ( ui.nodes.back ( ).words == ( i == 1 ? "Speichern" : "Save" ), "a note that wraps is translated before it is cut into lines" );
		gui::nodes_end ( ui );

	}

	report.expect ( ids [ 0 ] == ids [ 1 ], "a button is the same one in every language" );

}

void tests::phrases_are_found_and_gathered ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-phrases", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	stock::list < stock::text > folders;
	stock::list < gui::language_table > known;
	gui::phrase_book book;
	stock::text path;
	stock::text why;

	folders.push ( root );
	build_write ( root, "de.phrases", "lathe phrases 1\nlanguage de \"Deutsch\"\nphrase \"Save\" \"Speichern\"\nphrase \"Undo\" \"\"\n" );
	build_write ( root, "broken.phrases", "lathe phrases 1\n" );
	workshop::phrasing_languages ( folders, known );
	report.expect ( known.count ( ) == 1 && known [ 0 ].name == "Deutsch", "only files that can be read are offered" );
	report.expect ( !workshop::phrasing_find ( folders, "../de", path ) && !workshop::phrasing_find ( folders, "fr", path ), "a language is a name in the folder, never a path" );

	bool fine = workshop::phrasing_find ( folders, "de", path ) && workshop::phrasing_open ( path, book, why );

	report.expect ( fine, why.get ( ) );
	book.gathering = true;
	gui::phrases_say ( &book, "Redo" );
	gui::phrases_say ( &book, "Redo" );
	gui::phrases_say ( &book, "Undo" );
	gui::phrases_say ( &book, "Save" );
	report.expect ( book.lacking.count ( ) == 2 && book.lacking [ 0 ] == "Redo" && book.lacking [ 1 ] == "Undo", "each word without a translation is gathered once" );

	stock::text written = gui::phrases_text ( book );
	gui::language_table again;

	fine = gui::phrases_read ( written.get ( ), written.size ( ), again, why );
	report.expect ( fine && again.strings.count ( ) == 3, "the gathered file opens again with each phrase once" );
	os::folder_remove_tree ( root );

}

void tests::phrases_that_come_along_can_be_read ( check& report ) {

	stock::text folder;
	stock::list < os::folder_entry > entries;

	if ( !code::build_sdk_folder ( folder ) ) {

		report.skip ( "the sdk folder is not beside this program" );

		return;

	}

	folder = stock::path_join ( stock::path_parent ( folder ), PHRASING_FOLDER );

	if ( !report.expect ( os::folder_list ( folder, entries ) == os::file_error::NONE && !entries.empty ( ), "Lathe brings languages along" ) )
		return;

	for ( const os::folder_entry& one : entries ) {

		gui::phrase_book book;
		stock::text why;

		bool fine = workshop::phrasing_open ( stock::path_join ( folder, one.name ), book, why );

		report.expect ( fine, why.get ( ) );
		report.expect ( one.name.starts ( book.table.code.get ( ) ), "a file has its language's code as its name" );

		for ( const gui::language_string& phrase : book.table.strings )
			report.expect ( !phrase.forms [ 0 ].empty ( ), phrase.key.get ( ) );

	}

}

void tests::phrases_tests ( suite& into ) {

	into.add ( "phrases_read_and_write", phrases_read_and_write );
	into.add ( "phrases_name_what_is_wrong", phrases_name_what_is_wrong );
	into.add ( "phrases_change_words_and_not_ids", phrases_change_words_and_not_ids );
	into.add ( "phrases_are_found_and_gathered", phrases_are_found_and_gathered );
	into.add ( "phrases_that_come_along_can_be_read", phrases_that_come_along_can_be_read );

}