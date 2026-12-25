#include "tests/translating_tests/translating_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "gui/languages/tongues/tongues.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/journal/journal.h"
#include "workshop/revising/revising.h"
#include "workshop/shell/shell.h"
#include "workshop/translating/translating.h"

bool tests::translating_make ( translating_bench& bench, check& report ) {

	stock::text why;

	if ( !needs_make ( bench.files, report ) || !report.expect ( workshop::project_open ( bench.files.project_file, bench.opened, why ), why.get ( ) ) )
		return false;

	bench.opened.strings = stock::text ( "../strings" );
	bench.opened.language = stock::text ( "en" );
	build_write ( bench.files.game, "strings/en.strings", "lathe strings 1\nlanguage en \"English\"\nstring menu.quit \"Quit\"\nstring menu.resume \"Resume\"\nstring score \"Score: {0}\"\nplural lives one \"{0} life\" other \"{0} lives\"\n" );
	build_write ( bench.files.game, "strings/pl.strings", "lathe strings 1\r\nlanguage pl \"Polski\"\r\nstring menu.resume \"Wznow\"\r\nstring score \"Wynik\"\r\n" );
	journal_bench_start ( bench.scene );
	workshop::actions_builtin ( bench.registry );
	bench.at.doc = &bench.scene.doc;
	bench.at.game = &bench.opened;

	return true;

}

stock::text tests::translating_words ( const translating_bench& bench, const char* relative ) {

	stock::text words;

	workshop::revising_load ( stock::path_join ( bench.files.game, relative ), words );

	return words;

}

bool tests::translating_runs ( translating_bench& bench, const char* line, check& report ) {

	workshop::action_result ran = workshop::actions_command ( bench.registry, bench.at, line );

	return report.expect ( ran.fine, ran.message.get ( ) );

}

void tests::translating_changes_one_line ( check& report ) {

	stock::text words ( "lathe strings 1\r\nlanguage fr \"F\"\r\n\r\nstring a \"1\"\r\nstring b \"2\"" );

	report.same ( workshop::translating_at ( words, stock::text ( "b" ) ), 5, "a text is found on its line, blank lines counted" );
	report.same ( workshop::translating_at ( words, stock::text ( "c" ) ), 0, "and one that is not there is not" );

	stock::text changed = workshop::translating_put ( words, stock::text ( "a" ), stock::text ( "string a \"3\"" ) );

	report.expect ( changed == "lathe strings 1\r\nlanguage fr \"F\"\r\n\r\nstring a \"3\"\r\nstring b \"2\"", "only its line changes, and the line endings stay" );
	changed = workshop::translating_put ( words, stock::text ( "b" ), stock::text ( ) );
	report.expect ( changed == "lathe strings 1\r\nlanguage fr \"F\"\r\n\r\nstring a \"1\"\r\n", "no line takes it out" );
	changed = workshop::translating_put ( words, stock::text ( "c" ), stock::text ( "string c \"4\"" ) );
	report.expect ( changed == "lathe strings 1\r\nlanguage fr \"F\"\r\n\r\nstring a \"1\"\r\nstring b \"2\"\nstring c \"4\"\n", "and a new one goes at the end" );

	gui::language_string one;

	one.key = stock::text ( "say" );
	one.forms [ PLURALS_OTHER ] = stock::text ( "a \"b\"\nc" );
	report.expect ( workshop::translating_line ( one ) == "string say \"a \\\"b\\\"\\nc\"", workshop::translating_line ( one ).get ( ) );
	one.counted = true;
	one.forms [ PLURALS_ONE ] = stock::text ( "d" );
	one.forms [ PLURALS_OTHER ] = stock::text ( "e" );
	report.expect ( workshop::translating_line ( one ) == "plural say one \"d\" other \"e\"", workshop::translating_line ( one ).get ( ) );

}

void tests::translating_actions_undo_in_one_step ( check& report ) {

	translating_bench bench;

	if ( !translating_make ( bench, report ) )
		return;

	stock::text english = translating_words ( bench, "strings/en.strings" );
	stock::text polish = translating_words ( bench, "strings/pl.strings" );

	translating_runs ( bench, "strings_set language=pl key=menu.quit text=\"Wyjdz\"", report );
	translating_runs ( bench, "strings_set language=pl key=lives form=few text=\"{0} zycia\"", report );
	translating_runs ( bench, "strings_set language=pl key=lives form=other text=\"{0} zyc\"", report );
	report.expect ( translating_words ( bench, "strings/pl.strings" ).ends ( "string score \"Wynik\"\r\nstring menu.quit \"Wyjdz\"\nplural lives few \"{0} zycia\" other \"{0} zyc\"\n" ), translating_words ( bench, "strings/pl.strings" ).get ( ) );
	translating_runs ( bench, "strings_remove key=menu.resume", report );
	report.expect ( translating_words ( bench, "strings/en.strings" ).find ( "menu.resume" ) < 0 && translating_words ( bench, "strings/pl.strings" ).find ( "menu.resume" ) < 0, "a text is taken out of every language" );
	workshop::journal_undo ( bench.scene.doc );
	report.expect ( translating_words ( bench, "strings/en.strings" ) == english && translating_words ( bench, "strings/pl.strings" ).find ( "menu.resume" ) >= 0, "and one undo brings it back to all of them" );

	for ( int32_t i = 0; i < 3; i++ )
		workshop::journal_undo ( bench.scene.doc );

	report.expect ( translating_words ( bench, "strings/pl.strings" ) == polish, "three more leave the file as it was, letter for letter" );
	translating_runs ( bench, "strings_language_add language=de name=Deutsch", report );
	report.expect ( translating_words ( bench, "strings/de.strings" ) == "lathe strings 1\nlanguage de \"Deutsch\"\n", "a new language starts as an empty table" );
	workshop::journal_undo ( bench.scene.doc );
	report.expect ( !os::file_exists ( stock::path_join ( bench.files.game, "strings/de.strings" ) ), "and undo takes its file away" );
	translating_runs ( bench, "strings_set language=pl key=score text=\"\"", report );
	report.expect ( translating_words ( bench, "strings/pl.strings" ).find ( "score" ) < 0 && translating_words ( bench, "strings/en.strings" ) == english, "an empty text goes out of that language only" );

}

void tests::translating_says_what_is_wrong ( check& report ) {

	translating_bench bench;

	if ( !translating_make ( bench, report ) )
		return;

	const char* wrong [ ] [ 2 ] = {
		{ "strings_set language=sv key=score text=a", "no string table for sv" },
		{ "strings_set language=en key=\"two words\" text=a", "cannot be a key" },
		{ "strings_remove key=nothing", "no language has a text named nothing" },
		{ "strings_language_add language=pl name=Polski", "has a string table already" },
		{ "strings_language_add language=\"a/b\" name=Outside", "is no language code" }
	};

	for ( const char* const ( &one ) [ 2 ] : wrong ) {

		workshop::action_result ran = workshop::actions_command ( bench.registry, bench.at, one [ 0 ] );

		report.expect ( !ran.fine && ran.message.find ( one [ 1 ] ) >= 0, ran.message.get ( ) );

	}

	build_write ( bench.files.game, "strings/xx.strings", "lathe strings 1\nlanguage xx \"X\"\nstring score\n" );

	stock::text english = translating_words ( bench, "strings/en.strings" );
	workshop::action_result ran = workshop::actions_command ( bench.registry, bench.at, "strings_remove key=score" );

	report.expect ( !ran.fine && ran.message.find ( "xx.strings, line 3" ) >= 0 && translating_words ( bench, "strings/en.strings" ) == english, "a table that does not read keeps a text from being removed anywhere" );
	bench.opened.strings = stock::text ( );
	ran = workshop::actions_command ( bench.registry, bench.at, "strings_list" );
	report.expect ( !ran.fine && ran.message.find ( "set strings in its settings" ) >= 0, "a project without a folder for them says so" );

}

void tests::translating_finds_gaps_and_places ( check& report ) {

	translating_bench bench;
	workshop::language_sheet sheet;

	if ( !translating_make ( bench, report ) )
		return;

	workshop::translating_read ( stock::path_join ( bench.files.game, "strings" ), stock::text ( "en" ), sheet );

	if ( !report.expect ( sheet.files.count ( ) == 2 && sheet.keys.count ( ) == 4, "two languages and four keys are read" ) )
		return;

	report.expect ( sheet.files [ 0 ].table.code == "en" && workshop::translating_gaps ( sheet, sheet.files [ 0 ] ) == 0, "the project's own language comes first and lacks nothing" );
	report.same ( workshop::translating_gaps ( sheet, sheet.files [ 1 ] ), 2, "the other lacks two" );
	report.expect ( workshop::translating_differs ( sheet, sheet.files [ 1 ], stock::text ( "score" ) ), "a text that lost its {0} is found" );
	report.expect ( !workshop::translating_gap ( sheet, stock::text ( "menu.resume" ) ) && workshop::translating_gap ( sheet, stock::text ( "lives" ) ) && workshop::translating_gap ( sheet, stock::text ( "score" ) ), "so only what needs work is listed as such" );

	gui::language_string braces;

	braces.forms [ PLURALS_OTHER ] = stock::text ( "{{0}} {2} {x}" );
	report.same ( static_cast < int32_t > ( workshop::translating_places ( braces ) ), 4, "doubled braces are no place" );

	for ( const gui::tongue_row& one : gui::tongues_table )
		report.expect ( gui::tongues_find ( one.code ) == &one && *one.name && *one.own, one.code );

	workshop::action_result listed = workshop::actions_command ( bench.registry, bench.at, "strings_list" );

	report.expect ( listed.fine && listed.value.find ( "pl\tPolski\t2 texts\t2 missing\t1 with other arguments" ) >= 0, listed.value.get ( ) );

}

void tests::plurals_follow_the_published_rules ( check& report ) {

	const int64_t counts [ TRANSLATING_COUNTS ] = { 0, 1, 2, 3, 5, 10, 11, 12, 20, 21, 22, 101, 111, 1000000 };
	const translating_forms rows [ ] = {
		{ "en", "o1oooooooooooo" },
		{ "fr", "11ooooooooooom" },
		{ "pt-BR", "11ooooooooooom" },
		{ "pt-PT", "o1ooooooooooom" },
		{ "es-419", "o1ooooooooooom" },
		{ "is", "o1ooooooo1o1oo" },
		{ "hi", "11oooooooooooo" },
		{ "ja", "oooooooooooooo" },
		{ "ru", "m1ffmmmmm1f1mm" },
		{ "pl", "m1ffmmmmmmfmmm" },
		{ "cs", "o1ffoooooooooo" },
		{ "ar", "z12fffmmmmmomo" },
		{ "hr", "o1ffooooo1f1oo" },
		{ "sl", "o12fooooooo1oo" },
		{ "lt", "o1fffoooo1f1oo" },
		{ "lv", "z1ooozzzz1o1zz" },
		{ "ro", "f1ffffffoooffo" },
		{ "he", "o12ooooooooooo" }
	};

	for ( const translating_forms& one : rows ) {

		stock::writer given;

		for ( int64_t count : counts )
			given.letter ( "z12fmo" [ gui::plurals_form ( gui::plurals_rule ( one.code ), count ) ] );

		report.expect ( stock::equal ( given.get ( ), one.forms ), stock::writer ( ).add ( one.code ).add ( " gives " ).add ( given.get ( ) ).add ( ", not " ).add ( one.forms ).get ( ) );

	}

}

void tests::languages_view_edits_every_language ( check& report ) {

	translating_bench bench;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::writer said;
	fonts::face font;

	if ( !translating_make ( bench, report ) )
		return;

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.scene.doc, bench.registry, bench.at, &font, true );
	workshop::shell_act ( made, "view_show view=languages" );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	report.expect ( shell_field ( made, "Resume" ) && shell_field ( made, "Wznow" ), "every language's words are there to change" );

	int32_t flaws = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );

	report.same ( flaws, 0, said.get ( ) );
	made.languages.picked = stock::text ( "lives" );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	report.expect ( shell_field ( made, "{0} life" ), "a picked text shows its forms" );
	flaws = shell_audit_notes ( made, 1920.0f, 1080.0f, said ) + shell_audit_notes ( made, 1100.0f, 700.0f, said );
	report.same ( flaws, 0, said.get ( ) );
	made.languages.gaps_only = true;

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	report.expect ( !shell_field ( made, "Resume" ) && shell_field ( made, "Wynik" ), "and the finished ones can be left out" );
	bench.opened.strings = stock::text ( );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	flaws = shell_audit_notes ( made, 1100.0f, 700.0f, said );
	report.same ( flaws, 0, said.get ( ) );

}

void tests::languages_view_keeps_long_tables_quick ( check& report ) {

	translating_bench bench;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::writer lines;
	fonts::face font;

	if ( !translating_make ( bench, report ) )
		return;

	lines.add ( "lathe strings 1\nlanguage en \"English\"\n" );

	for ( int32_t i = 0; i < 3000; i++ )
		lines.add ( "string part" ).number ( i / 100 ).add ( ".line" ).number ( i ).add ( " \"words " ).number ( i ).add ( "\"\n" );

	build_write ( bench.files.game, "strings/en.strings", lines.get ( ) );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.scene.doc, bench.registry, bench.at, &font, true );
	workshop::shell_act ( made, "view_show view=languages" );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	int32_t parts = made.ui.nodes.count ( );

	report.expect ( shell_field ( made, "words 0" ) && parts < 3000, stock::writer ( ).add ( "3,000 texts take " ).number ( parts ).add ( " parts of the window, since only the ones in sight are made" ).get ( ) );
	made.languages.find = stock::text ( "words 2999" );

	for ( int32_t i = 0; i < 3; i++ )
		shell_frame_point ( made, 0.0f, 0.0f, false );

	report.expect ( shell_field ( made, "words 2999" ) && !shell_field ( made, "words 0" ), "and a search finds the last" );

}

void tests::translating_tests ( suite& into ) {

	into.add ( "translating_changes_one_line", translating_changes_one_line );
	into.add ( "translating_actions_undo_in_one_step", translating_actions_undo_in_one_step );
	into.add ( "translating_says_what_is_wrong", translating_says_what_is_wrong );
	into.add ( "translating_finds_gaps_and_places", translating_finds_gaps_and_places );
	into.add ( "plurals_follow_the_published_rules", plurals_follow_the_published_rules );
	into.add ( "languages_view_edits_every_language",languages_view_edits_every_language );
	into.add ( "languages_view_keeps_long_tables_quick", languages_view_keeps_long_tables_quick );

}