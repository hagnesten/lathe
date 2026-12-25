#include "tests/exchanging_tests/exchanging_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "gui/languages/disguising/disguising.h"
#include "gui/languages/trading/formulas/formulas.h"
#include "stock/strings/writer/writer.h"
#include "workshop/exchanging/exchanging.h"
#include "workshop/journal/journal.h"
#include "workshop/shell/shell.h"

bool tests::exchanging_refuses ( translating_bench& bench, const char* line, const char* because, check& report ) {

	workshop::action_result ran = workshop::actions_command ( bench.registry, bench.at, line );

	return report.expect ( !ran.fine && ran.message.find ( because ) >= 0, ran.message.get ( ) );

}

void tests::exchanging_rules_match_their_formulas ( check& report ) {

	for ( int32_t rule = 0; rule < PLURALS_RULES; rule++ ) {

		const char* formula = gui::formulas_rules [ rule ];
		int32_t order [ PLURALS_FORMS ] = { };
		int32_t forms = gui::formulas_forms ( rule, order );
		int32_t wrong = 0;

		for ( int64_t n = 0; n <= FORMULAS_COUNTS; n++ ) {

			int64_t count = n < FORMULAS_COUNTS ? n : PLURALS_MILLION;
			int64_t picked = -1;
			bool read = gui::formulas_pick ( formula, stock::length ( formula ), count, picked );

			if ( !read || picked < 0 || picked >= forms || order [ picked ] != gui::plurals_form ( rule, count ) )
				wrong++;

		}

		report.same ( wrong, 0, formula );

		for ( int32_t i = 0; i < forms; i++ )
			report.same ( gui::formulas_form ( formula, stock::length ( formula ), rule, i ), order [ i ], formula );

	}

}

void tests::exchanging_formulas_are_read_safely ( check& report ) {

	const char* wrong [ ] = { "", "n==", "(n", "n%0", "n ? 1", "n;", "m", "1 2" };
	stock::text deep = stock::writer ( ).repeat ( '(', 5000 ).letter ( 'n' ).repeat ( ')', 5000 ).take ( );
	int64_t picked = 0;

	for ( const char* one : wrong )
		report.expect ( !gui::formulas_pick ( one, stock::length ( one ), 3, picked ), one );

	report.expect ( !gui::formulas_pick ( deep.get ( ), deep.size ( ), 3, picked ), "brackets nested without end are refused" );
	report.expect ( gui::formulas_pick ( " ( n > 2 ) ", 11, 3, picked ) && picked == 1, "spaces are allowed" );

}

void tests::exchanging_files_go_out_and_back_unchanged ( check& report ) {

	translating_bench bench;

	if ( !translating_make ( bench, report ) )
		return;

	build_write ( bench.files.game, "strings/pl.strings", "lathe strings 1\r\n# kept\r\nlanguage pl \"Polski\"\r\nstring menu.resume \"Wzn\xC3\xB3w \\\"gr\xC4\x99\\\"\\n\\\\ <b> & ;,\"\r\nplural lives one \"{0} raz\" few \"{0} razy\" many \"{0} raz\xC3\xB3w\" other \"{0} razu\"\r\n" );

	stock::text english = translating_words ( bench, "strings/en.strings" );
	stock::text polish = translating_words ( bench, "strings/pl.strings" );
	const char* files [ ] = { "out/pl.po", "out/pl.xliff", "out/all.csv" };

	for ( const char* file : files ) {

		translating_runs ( bench, stock::writer ( ).add ( "strings_export language=pl path=" ).add ( file ).take ( ).get ( ), report );

		workshop::action_result ran = workshop::actions_command ( bench.registry, bench.at, stock::writer ( ).add ( "strings_import path=" ).add ( file ).take ( ).get ( ) );

		report.expect ( ran.fine && ran.message == "changed 0 texts", stock::writer ( ).add ( file ).add ( ": " ).add ( ran.message ).get ( ) );
		report.expect ( translating_words ( bench, "strings/pl.strings" ) == polish && translating_words ( bench, "strings/en.strings" ) == english, file );

		build_write ( bench.files.game, "strings/pl.strings", "lathe strings 1\nlanguage pl \"Polski\"\n" );
		translating_runs ( bench, stock::writer ( ).add ( "strings_import path=" ).add ( file ).take ( ).get ( ), report );

		stock::text back = translating_words ( bench, "strings/pl.strings" );

		report.expect ( back.find ( "string menu.resume \"Wzn\xC3\xB3w \\\"gr\xC4\x99\\\"\\n\\\\ <b> & ;,\"" ) >= 0, back.get ( ) );
		report.expect ( back.find ( "one \"{0} raz\" few \"{0} razy\" many \"{0} raz\xC3\xB3w\"" ) >= 0, back.get ( ) );
		build_write ( bench.files.game, "strings/pl.strings", polish.get ( ) );

	}

}

void tests::exchanging_takes_what_a_translator_changed ( check& report ) {

	translating_bench bench;

	if ( !translating_make ( bench, report ) )
		return;

	stock::text polish = translating_words ( bench, "strings/pl.strings" );

	build_write ( bench.files.game, "back.csv", "\xEF\xBB\xBFkey;form;pl\r\nmenu.quit;;\"Wyjd\xC5\xBA; teraz\"\r\nlives;one;{0} raz\r\nlives;few;{0} razy\r\nmenu.resume;;\r\nmenu.gone;;Nic\r\n" );

	workshop::action_result ran = workshop::actions_command ( bench.registry, bench.at, "strings_import path=back.csv" );
	stock::text words = translating_words ( bench, "strings/pl.strings" );

	report.expect ( ran.fine && ran.message == "changed 2 texts; left out 1 the game does not have", ran.message.get ( ) );
	report.expect ( words.starts ( polish.get ( ) ), "the lines that did not change stay as they were" );
	report.expect ( words.find ( "string menu.quit \"Wyjd\xC5\xBA; teraz\"\n" ) >= 0, words.get ( ) );
	report.expect ( words.find ( "plural lives one \"{0} raz\" few \"{0} razy\" other \"{0} razy\"\n" ) >= 0, words.get ( ) );
	workshop::journal_undo ( bench.scene.doc );
	report.expect ( translating_words ( bench, "strings/pl.strings" ) == polish, "one undo takes the whole import back" );

}

void tests::exchanging_reads_files_of_other_programs ( check& report ) {

	translating_bench bench;

	if ( !translating_make ( bench, report ) )
		return;

	build_write ( bench.files.game, "other.po", "# made elsewhere\nmsgid \"\"\nmsgstr \"\"\n\"Language: pl\\n\"\n\"Plural-Forms: nplurals=3; plural=(n==1 ? 0 : n%10>=2 && n%10<=4 && (n%100<10 || n%100>=20) ? 1 : 2);\\n\"\n\n#: menu.cpp:4\nmsgid \"Quit\"\nmsgstr \"\"\n\"Wyj\"\n\"dz\"\n\n#, fuzzy\nmsgid \"Resume\"\nmsgstr \"Zgadywane\"\n\nmsgid \"{0} life\"\nmsgid_plural \"{0} lives\"\nmsgstr[0] \"{0} raz\"\nmsgstr[1] \"{0} razy\"\nmsgstr[2] \"{0} razow\"\n\n#~ msgid \"Old\"\n#~ msgstr \"Stary\"\n" );

	workshop::action_result ran = workshop::actions_command ( bench.registry, bench.at, "strings_import path=other.po" );
	stock::text words = translating_words ( bench, "strings/pl.strings" );

	report.expect ( ran.fine && ran.message == "changed 2 texts", ran.message.get ( ) );
	report.expect ( words.find ( "string menu.quit \"Wyjdz\"" ) >= 0, "a text without a key is found by its words" );
	report.expect ( words.find ( "few \"{0} razy\" many \"{0} razow\"" ) >= 0, words.get ( ) );
	report.expect ( words.find ( "Zgadywane" ) < 0, "a translation marked as a guess is left out" );

	build_write ( bench.files.game, "newer.xliff", "<?xml version=\"1.0\"?>\n<xliff version=\"2.0\" srcLang=\"en\" trgLang=\"pl\" xmlns=\"urn:oasis:names:tc:xliff:document:2.0\"><file id=\"f\"><unit id=\"1\" name=\"score\"><segment><source>Score: {0}</source><target>Punkty: {0}</target></segment></unit></file></xliff>" );
	ran = workshop::actions_command ( bench.registry, bench.at, "strings_import path=newer.xliff" );
	report.expect ( ran.fine && translating_words ( bench, "strings/pl.strings" ).find ( "string score \"Punkty: {0}\"\r\n" ) >= 0, ran.message.get ( ) );

}

void tests::exchanging_says_what_is_wrong ( check& report ) {

	translating_bench bench;

	if ( !translating_make ( bench, report ) )
		return;

	stock::text polish = translating_words ( bench, "strings/pl.strings" );

	build_write ( bench.files.game, "open.po", "msgid \"\"\nmsgstr \"Language: pl\\n\"\n\nmsgid \"Quit\nmsgstr \"a\"\n" );
	build_write ( bench.files.game, "silent.po", "msgid \"Quit\"\nmsgstr \"a\"\n" );
	build_write ( bench.files.game, "swedish.po", "msgid \"\"\nmsgstr \"Language: sv\\n\"\n\nmsgid \"Quit\"\nmsgstr \"a\"\n" );
	build_write ( bench.files.game, "bare.csv", "name,pl\nmenu.quit,a\n" );
	build_write ( bench.files.game, "form.csv", "key,form,pl\nlives,several,a\n" );
	build_write ( bench.files.game, "page.xliff", "<html></html>" );
	build_write ( bench.files.game, "cut.xliff", "<xliff><file>" );
	exchanging_refuses ( bench, "strings_import path=open.po", "open.po, line 4", report );
	exchanging_refuses ( bench, "strings_import path=silent.po", "does not say its language", report );
	exchanging_refuses ( bench, "strings_import path=swedish.po", "no string table for sv", report );
	exchanging_refuses ( bench, "strings_import path=bare.csv", "names the columns", report );
	exchanging_refuses ( bench, "strings_import path=form.csv", "row 2", report );
	exchanging_refuses ( bench, "strings_import path=page.xliff", "no XLIFF file", report );
	exchanging_refuses ( bench, "strings_import path=cut.xliff", "cut.xliff, line", report );
	exchanging_refuses ( bench, "strings_import path=nothing.po", "cannot be read", report );
	exchanging_refuses ( bench, "strings_import path=notes.txt", ".po, .xliff, .xlf or .csv", report );
	exchanging_refuses ( bench, "strings_export path=a.po", "name a language", report );
	exchanging_refuses ( bench, "strings_export path=a.po language=en", "not the project's own", report );
	report.expect ( translating_words ( bench, "strings/pl.strings" ) == polish, "and nothing changes" );
	translating_runs ( bench, "strings_import path=silent.po language=pl", report );
	report.expect ( translating_words ( bench, "strings/pl.strings" ).find ( "string menu.quit \"a\"" ) >= 0, "a file that does not say its language can be told" );

}

void tests::disguising_shows_what_will_not_fit ( check& report ) {

	gui::language_set set;
	gui::language_table table;
	stock::text why;
	const char* words = "lathe strings 1\nlanguage en \"English\"\nstring go \"Go {0} {{x}}\"\nplural lives one \"{0} life\" other \"{0} lives\"\n";

	if ( !report.expect ( gui::strings_read ( words, stock::length ( words ), table, why ), why.get ( ) ) )
		return;

	set.tables.push ( table );
	set.fallback = 0;
	set.current = 0;
	report.expect ( !gui::strings_pick ( set, "fr" ) && set.tables.count ( ) == 1, "a language the game lacks is still refused" );

	if ( !report.expect ( gui::strings_pick ( set, "en-XA" ) && set.current == 1, "the long test language is always there" ) )
		return;

	const gui::language_table& made = set.tables [ 1 ];
	const stock::text& go = made.strings [ gui::strings_find ( made, "go" ) ].forms [ PLURALS_OTHER ];

	report.expect ( go == "[\xC4\x9C\xC3\xB6 {0} {{\xE1\xBA\x8B}} ~~~~~]", go.get ( ) );
	report.expect ( made.strings [ gui::strings_find ( made, "lives" ) ].forms [ PLURALS_ONE ].find ( "{0}" ) >= 0, "plural forms keep their arguments" );
	report.expect ( gui::strings_pick ( set, "en-XA" ) && set.tables.count ( ) == 2, "and it is made once" );
	report.expect ( gui::strings_pick ( set, "ar-XB" ), "so is the one that runs right to left" );

	const stock::text& turned = set.tables [ 2 ].strings [ gui::strings_find ( set.tables [ 2 ], "go" ) ].forms [ PLURALS_OTHER ];

	report.expect ( turned.starts ( "\xE2\x80\x8F\xE2\x80\xAEGo\xE2\x80\xAC {0}" ), turned.get ( ) );

}

void tests::exchanging_buttons_ask_for_a_file ( check& report ) {

	translating_bench bench;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !translating_make ( bench, report ) )
		return;

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.scene.doc, bench.registry, bench.at, &font, true );
	workshop::shell_act ( made, "view_show view=languages" );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	shell_click ( made, gui::node_kind::BUTTON, "Import..." );
	report.expect ( made.settings_browse == EXCHANGING_BROWSE "import", made.settings_browse.get ( ) );

}

void tests::exchanging_tests ( suite& into ) {

	into.add ( "exchanging_rules_match_their_formulas", exchanging_rules_match_their_formulas );
	into.add ( "exchanging_formulas_are_read_safely", exchanging_formulas_are_read_safely );
	into.add ( "exchanging_files_go_out_and_back_unchanged", exchanging_files_go_out_and_back_unchanged );
	into.add ( "exchanging_takes_what_a_translator_changed", exchanging_takes_what_a_translator_changed );
	into.add ( "exchanging_reads_files_of_other_programs", exchanging_reads_files_of_other_programs );
	into.add ( "exchanging_says_what_is_wrong", exchanging_says_what_is_wrong );
	into.add ( "disguising_shows_what_will_not_fit", disguising_shows_what_will_not_fit );
	into.add ( "exchanging_buttons_ask_for_a_file", exchanging_buttons_ask_for_a_file );

}