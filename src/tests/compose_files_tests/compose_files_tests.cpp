#include "tests/compose_files_tests/compose_files_tests.h"
#include "tests/window_tests/window_tests.h"
#include "tests/typing_tests/typing_tests.h"
#include "os/window/keysyms/keysyms.h"
#include "os/window/window_null/window_null.h"
#include "os/process/environment/environment.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::compose_files_names [ COMPOSE_FILES_TESTS_KEPT ] = { "XCOMPOSEFILE", "HOME", "XLOCALEDIR", "LC_ALL", "LC_CTYPE", "XDG_CONFIG_HOME" };

stock::text tests::compose_files_typed ( const os::compose_table* table, const uint32_t* keysyms, int32_t count ) {

	os::compose_state state;
	stock::list < uint32_t > out;
	stock::writer made;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t given = os::compose_type ( table, state, keysyms [ i ], out );

		if ( given == COMPOSE_PASS ) {

			uint32_t letter = os::keysym_letter ( keysyms [ i ] );

			if ( letter != 0 )
				made.code ( letter );

			continue;

		}

		for ( uint32_t code : out )
			made.code ( code );

	}

	return stock::text ( made.get ( ), made.size ( ) );

}

bool tests::compose_files_write ( const stock::text& folder, const char* name, const char* words ) {

	stock::text path = stock::path_join ( folder, stock::text ( name ) );

	os::folder_create ( stock::path_parent ( path ) );

	return os::file_save ( path, words, stock::length ( words ) ) == os::file_error::NONE;

}

void tests::compose_files_keep ( compose_files_kept& kept ) {

	for ( int32_t i = 0; i < COMPOSE_FILES_TESTS_KEPT; i++ )
		kept.had [ i ] = os::environment_get ( compose_files_names [ i ], kept.values [ i ] );

}

void tests::compose_files_restore ( const compose_files_kept& kept ) {

	for ( int32_t i = 0; i < COMPOSE_FILES_TESTS_KEPT; i++ )
		os::environment_set ( compose_files_names [ i ], kept.had [ i ] ? kept.values [ i ].get ( ) : nullptr );

}

bool tests::compose_files_system ( check& report, stock::text& folder ) {

	const char* locale = "# a system's sequences\n<Multi_key> <a> <e> : \"\xC3\xA6\" ae\n<dead_acute> <e> : \"\xC3\xA9\" eacute\n<Multi_key> <minus> <minus> <minus> : \"\xE2\x80\x94\" U2014\n<Multi_key> <q> : \"q-prefix\"\n";
	bool made = os::folder_temp_make ( "lathe-compose-test", folder ) == os::file_error::NONE;

	made = made && compose_files_write ( folder, "system/compose.dir", "# compose files\nen_US.UTF-8/Compose:\t\ten_US.UTF-8\nxx_XX.UTF-8/Compose:\t\txx_XX.UTF-8\n" );
	made = made && compose_files_write ( folder, "system/locale.alias", "# aliases\nxx_XX.utf8:\t\txx_XX.UTF-8\nxx_XX\t\t\txx_XX.UTF-8\n" );
	made = made && compose_files_write ( folder, "system/xx_XX.UTF-8/Compose", locale );

	return report.expect ( made, "a scratch locale folder with compose.dir, locale.alias and a Compose file is made" );

}

void tests::compose_files_read_sequences_includes_and_overrides ( check& report ) {

	stock::text folder;

	if ( !compose_files_system ( report, folder ) )
		return;

	const char* user =
		"include \"%L\"\n"
		"include \"%H/more.compose\"\n"
		"<Multi_key> <a> <e> : \"AE!\"\n"
		"<Multi_key> <q> <q> : \"\\\"quoted\\\" \\\\ \\x41\\101\"\n"
		"<Multi_key> <minus> <minus> : \"short\"\n"
		"<Multi_key> <s> <h> <r> <u> <g> : \"\xC2\xAF\\\\_(\xE3\x83\x84)_/\xC2\xAF\"\n"
		"<Multi_key> <c> <a> <f> : cafe_bogus\n"
		"<Multi_key> <unknown_name> <x> : \"x\"\n"
		"<Multi_key> <z> : \"\\377\"\n"
		"!Ctrl <Multi_key> <c> <c> : \"cc\"\n"
		"\t<Multi_key> <a> <a> : aring\n"
		"<dead_belowdot> <a> : \"\xE1\xBA\xA1\"  # a comment after it\n"
		"include \"%Z\"\n";
	os::compose_where where;
	os::compose_table table;
	os::compose_table looped;

	where.home = stock::path_join ( folder, stock::text ( "home" ) );
	where.system = stock::path_join ( folder, stock::text ( "system" ) );
	where.locale = os::compose_locale_file ( where.system, stock::text ( "xx_XX.utf8" ) );
	compose_files_write ( folder, "home/.XCompose", user );
	compose_files_write ( folder, "home/more.compose", "<Multi_key> <m> <o> : \"more\"\n" );
	compose_files_write ( folder, "home/a.compose", "include \"%H/b.compose\"\n<Multi_key> <l> <a> : \"A\"\n" );
	compose_files_write ( folder, "home/b.compose", "include \"%H/a.compose\"\n<Multi_key> <l> <b> : \"B\"\n" );
	report.same ( where.locale, stock::path_join ( where.system, stock::text ( "xx_XX.UTF-8/Compose" ) ).get ( ), "the locale's Compose file is found through locale.alias and compose.dir, as X finds it" );
	report.expect ( os::compose_file_read ( table, stock::path_join ( where.home, stock::text ( ".XCompose" ) ), where, 0 ), "the user's ~/.XCompose is read" );
	report.same ( table.files, 3, "with the locale's file it includes through %L and another through %H" );
	report.same ( table.refused, 5, "lines with an unknown keysym, no result, text that is not UTF-8, an unknown % or a sequence that starts a longer one are refused" );

	const uint32_t multi_ae [ 3 ] = { COMPOSE_MULTI, 'a', 'e' };
	const uint32_t acute_e [ 2 ] = { 0xFE51u, 'e' };
	const uint32_t dashes [ 4 ] = { COMPOSE_MULTI, '-', '-', '-' };
	const uint32_t quoted [ 3 ] = { COMPOSE_MULTI, 'q', 'q' };
	const uint32_t prefix [ 2 ] = { COMPOSE_MULTI, 'q' };
	const uint32_t more [ 3 ] = { COMPOSE_MULTI, 'm', 'o' };
	const uint32_t shrug [ 6 ] = { COMPOSE_MULTI, 's', 'h', 'r', 'u', 'g' };
	const uint32_t modified [ 3 ] = { COMPOSE_MULTI, 'c', 'c' };
	const uint32_t ring [ 3 ] = { COMPOSE_MULTI, 'a', 'a' };
	const uint32_t dotted [ 2 ] = { 0xFE60u, 'a' };
	const uint32_t unfit [ 2 ] = { 0xFE51u, 'q' };
	const uint32_t builtin [ 3 ] = { COMPOSE_MULTI, 's', 's' };
	const uint32_t plain [ 3 ] = { 'x', 0xFFE1u, 'Y' };
	const uint32_t loop_a [ 3 ] = { COMPOSE_MULTI, 'l', 'a' };
	const uint32_t loop_b [ 3 ] = { COMPOSE_MULTI, 'l', 'b' };

	report.same ( compose_files_typed ( &table, multi_ae, 3 ), "AE!", "a later line takes over a sequence the locale's file gave" );
	report.same ( compose_files_typed ( &table, acute_e, 2 ), "\xC3\xA9", "the locale's own sequences come through the include" );
	report.same ( compose_files_typed ( &table, dashes, 4 ), "\xE2\x80\x94", "a refused shorter line leaves the longer sequence alone" );
	report.same ( compose_files_typed ( &table, quoted, 3 ), "\"quoted\" \\ AA", "quotes, backslashes, hex and octal escapes are read" );
	report.same ( compose_files_typed ( &table, prefix, 2 ), "", "a shorter sequence a later one goes through is taken over and only waits" );
	report.same ( compose_files_typed ( &table, more, 3 ), "more", "%H names the home folder" );
	report.same ( compose_files_typed ( &table, shrug, 6 ), "\xC2\xAF\\_(\xE3\x83\x84)_/\xC2\xAF", "a long sequence types a whole string" );
	report.same ( compose_files_typed ( &table, modified, 3 ), "cc", "modifiers before a sequence are passed over" );
	report.same ( compose_files_typed ( &table, ring, 3 ), "\xC3\xA5", "a keysym alone as the result types its letter" );
	report.same ( compose_files_typed ( &table, dotted, 2 ), "\xE1\xBA\xA1", "dead keys beyond the built-in table work, with a comment after the line" );
	report.same ( compose_files_typed ( &table, unfit, 2 ), "'q", "a dead key the files have nothing for falls back to the built-in table" );
	report.same ( compose_files_typed ( &table, builtin, 3 ), "\xC3\x9F", "and so does a Compose sequence they lack" );
	report.same ( compose_files_typed ( &table, plain, 3 ), "xY", "keys that start nothing type as they are" );
	report.expect ( os::compose_file_read ( looped, stock::path_join ( where.home, stock::text ( "a.compose" ) ), where, 0 ), "two files that include each other are read" );
	report.expect ( looped.files == COMPOSE_FILE_DEPTH + 1 && compose_files_typed ( &looped, loop_a, 3 ) == "A" && compose_files_typed ( &looped, loop_b, 3 ) == "B", "and the loop stops at the include depth with both files' sequences" );

	stock::text long_path = stock::path_join ( where.home, stock::text ( "more.compose" ) );
	os::file made;

	report.expect ( made.open ( long_path, os::file_mode::WRITE ) == os::file_error::NONE && made.truncate ( COMPOSE_FILE_MOST + 1 ) == os::file_error::NONE, "an included file grows past what Lathe reads" );
	made.close ( );
	report.expect ( !os::compose_file_read ( looped, long_path, where, 0 ), "a file past the limit is refused" );
	report.expect ( os::folder_remove_tree ( folder ) == os::file_error::NONE, "the scratch folder is removed" );

}

void tests::compose_files_are_found_where_x_looks ( check& report ) {

	stock::text folder;
	compose_files_kept kept;
	os::compose_table table;
	const uint32_t multi_ae [ 3 ] = { COMPOSE_MULTI, 'a', 'e' };

	if ( !compose_files_system ( report, folder ) )
		return;

	stock::text system = stock::path_join ( folder, stock::text ( "system" ) );
	stock::text home = stock::path_join ( folder, stock::text ( "home" ) );
	stock::text config = stock::path_join ( folder, stock::text ( "config" ) );
	stock::text explicit_file = stock::path_join ( folder, stock::text ( "mine.compose" ) );

	compose_files_keep ( kept );
	os::environment_set ( "XCOMPOSEFILE", nullptr );
	os::environment_set ( "XLOCALEDIR", system.get ( ) );
	os::environment_set ( "LC_ALL", "xx_XX" );
	os::environment_set ( "LC_CTYPE", nullptr );
	os::environment_set ( "HOME", home.get ( ) );
	os::environment_set ( "XDG_CONFIG_HOME", config.get ( ) );
	report.expect ( os::compose_files_load ( table ) && compose_files_typed ( &table, multi_ae, 3 ) == "\xC3\xA6", "with no file of the user's the locale's Compose file in XLOCALEDIR is read" );
	compose_files_write ( folder, "config/XCompose", "<Multi_key> <a> <e> : \"config\"\n" );
	report.expect ( os::compose_files_load ( table ) && compose_files_typed ( &table, multi_ae, 3 ) == "config", "an XCompose in XDG_CONFIG_HOME comes before it" );
	compose_files_write ( folder, "home/.XCompose", "<Multi_key> <a> <e> : \"home\"\n" );
	report.expect ( os::compose_files_load ( table ) && compose_files_typed ( &table, multi_ae, 3 ) == "home", "~/.XCompose comes before that" );
	compose_files_write ( folder, "mine.compose", "<Multi_key> <a> <e> : \"chosen\"\n" );
	os::environment_set ( "XCOMPOSEFILE", explicit_file.get ( ) );
	report.expect ( os::compose_files_load ( table ) && compose_files_typed ( &table, multi_ae, 3 ) == "chosen", "and XCOMPOSEFILE comes first of all" );
	os::environment_set ( "XCOMPOSEFILE", nullptr );
	os::environment_set ( "LC_ALL", "C" );
	os::folder_remove_tree ( home );
	os::folder_remove_tree ( config );
	report.expect ( !os::compose_files_load ( table ) && table.sequences == 0, "the C locale is read as en_US.UTF-8, which this locale folder lacks, so nothing is read" );
	compose_files_restore ( kept );
	report.expect ( os::folder_remove_tree ( folder ) == os::file_error::NONE, "the scratch folder is removed and the environment put back" );

}

void tests::compose_files_read_the_systems_own_file ( check& report ) {

	os::compose_where where;
	os::compose_table table;

	where.system = stock::text ( COMPOSE_FILE_SYSTEM );
	where.locale = os::compose_locale_file ( where.system, stock::text ( "C.UTF-8" ) );

	if ( where.locale.empty ( ) || !os::file_exists ( where.locale ) ) {

		report.skip ( "this system has no X locale folder with Compose files" );

		return;

	}

	const uint32_t ligature [ 3 ] = { COMPOSE_MULTI, 'o', 'e' };
	const uint32_t heart [ 3 ] = { COMPOSE_MULTI, '<', '3' };
	const uint32_t dotted [ 2 ] = { 0xFE60u, 'a' };
	const uint32_t hooked [ 2 ] = { 0xFE61u, 'a' };

	report.expect ( os::compose_file_read ( table, where.locale, where, 0 ), "the system's Compose file for C.UTF-8 is found and read" );
	report.expect ( table.sequences > 3000 && table.refused < table.sequences, "thousands of its sequences are taken; those naming Greek, Cyrillic, Hebrew or kana keysyms, which Lathe's keyboard layer does not give, are left out" );
	report.same ( compose_files_typed ( &table, ligature, 3 ), "\xC5\x93", "Compose o e types the oe ligature from it" );
	report.same ( compose_files_typed ( &table, heart, 3 ), "\xE2\x99\xA5", "Compose < 3 types a heart" );
	report.expect ( compose_files_typed ( &table, dotted, 2 ) == "\xE1\xBA\xA1" && compose_files_typed ( &table, hooked, 2 ) == "\xE1\xBA\xA3", "and dead keys the built-in table lacks work" );

}

void tests::wayland_compose_file_sequences_type_through_the_window ( check& report ) {

	stock::text folder;
	stock::text scratch;
	compose_files_kept kept;

	if ( !window_null_able ( report, folder ) )
		return;

	if ( compose_files_system ( report, scratch ) ) {

		stock::text mine = stock::path_join ( scratch, stock::text ( "mine.compose" ) );

		compose_files_keep ( kept );
		compose_files_write ( scratch, "mine.compose", "<Multi_key> <q> <a> : \"quack \xF0\x9F\xA6\x86\"\n<dead_acute> <a> : \"\xC3\x81!\"\n" );
		os::environment_set ( "XCOMPOSEFILE", mine.get ( ) );
		os::compose_files_forget ( );

		os::window* opened = window_null_open ( "Lathe compose file", false );

		if ( report.expect ( opened != nullptr, "a window opens on the null compositor" ) ) {

			typing_press ( opened, os::key::MENU );
			typing_press ( opened, os::key::Q );
			typing_press ( opened, os::key::A );
			typing_press ( opened, os::key::EQUAL );
			typing_press ( opened, os::key::A );
			typing_press ( opened, os::key::EQUAL );
			typing_press ( opened, os::key::E );
			report.same ( typing_events ( opened, true ).typed, "quack \xF0\x9F\xA6\x86\xC3\x81!\xC3\xA9", "sequences from XCOMPOSEFILE type through the window, and the built-in table fills in what it lacks" );
			os::window_close ( opened );

		}

		compose_files_restore ( kept );
		os::compose_files_forget ( );
		os::folder_remove_tree ( scratch );

	}

	window_null_done ( report, folder );

}

void tests::compose_files_tests ( suite& into ) {

	into.add ( "compose_files_read_sequences_includes_and_overrides", compose_files_read_sequences_includes_and_overrides );
	into.add ( "compose_files_are_found_where_x_looks", compose_files_are_found_where_x_looks );
	into.add ( "compose_files_read_the_systems_own_file", compose_files_read_the_systems_own_file );
	into.add ( "wayland_compose_file_sequences_type_through_the_window", wayland_compose_file_sequences_type_through_the_window );

}