#include "tests/spawn_tests/spawn_tests.h"
#include "os/process/console/console.h"
#include "os/process/control/control.h"
#include "os/process/environment/environment.h"
#include "os/process/machine/machine.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hex/hex.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int64_t tests::spawn_number ( const stock::text& from ) {

	int64_t value = 0;

	for ( int32_t i = 0; i < from.size ( ) && from [ i ] >= '0' && from [ i ] <= '9'; i++ )
		value = value * 10 + ( from [ i ] - '0' );

	return value;

}

char tests::spawn_pattern ( int64_t at, int32_t stream ) {

	return static_cast < char > ( 'a' + ( at * 7 + at / 4093 + stream * 3 ) % 26 );

}

int32_t tests::spawn_helper ( const stock::list < stock::text >& arguments ) {

	stock::text mode = arguments.count ( ) > 2 ? arguments [ 2 ] : stock::text ( );
	stock::writer out;

	if ( mode == "echo" ) {

		for ( int32_t i = 3; i < arguments.count ( ); i++ )
			out.add ( stock::hex_write ( arguments [ i ].get ( ), arguments [ i ].size ( ) ) ).letter ( '\n' );

	} else if ( mode == "flood" ) {

		char chunk [ SPAWN_TESTS_CHUNK ];

		for ( int64_t at = 0; at < SPAWN_TESTS_FLOOD; at += SPAWN_TESTS_CHUNK ) {

			for ( int32_t stream = 1; stream <= 2; stream++ ) {

				for ( int32_t i = 0; i < SPAWN_TESTS_CHUNK; i++ )
					chunk [ i ] = spawn_pattern ( at + i, stream );

				if ( stream == 1 )
					os::console_write ( chunk, SPAWN_TESTS_CHUNK );
				else
					os::console_error ( chunk, SPAWN_TESTS_CHUNK );

			}

		}

	} else if ( mode == "exit" && arguments.count ( ) > 3 ) {

		return static_cast < int32_t > ( spawn_number ( arguments [ 3 ] ) );

	} else if ( mode == "sleep" && arguments.count ( ) > 3 ) {

		os::clock_rest ( spawn_number ( arguments [ 3 ] ) * 1000000 );

	} else if ( mode == "input" ) {

		char chunk [ SPAWN_TESTS_CHUNK ];
		int64_t total = 0;

		for ( ;; ) {

			int64_t got = os::console_read ( chunk, SPAWN_TESTS_CHUNK );

			if ( got <= 0 )
				break;

			os::console_write ( chunk, got );
			total += got;

		}

		out.number ( total );
		os::console_error ( out.get ( ), out.size ( ) );
		out.clear ( );

	} else if ( mode == "environment" ) {

		for ( int32_t i = 3; i < arguments.count ( ); i++ ) {

			stock::text value;

			if ( os::environment_get ( arguments [ i ].get ( ), value ) )
				out.add ( arguments [ i ] ).letter ( '=' ).add ( value ).letter ( '\n' );
			else
				out.add ( arguments [ i ] ).add ( "!\n" );

		}

	} else if ( mode == "folder" ) {

		stock::text here;

		os::folder_current ( here );
		out.add ( here );

	} else if ( mode == "parent" ) {

		os::process child;

		if ( !child.start ( spawn_self ( "sleep" ) ) )
			return 3;

		out.natural ( child.id ( ) ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );
		os::process_exit ( 0 );

	} else {

		return 2;

	}

	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}

os::spawn_settings tests::spawn_self ( const char* mode ) {

	os::spawn_settings settings;

	os::program_path ( settings.program );
	settings.arguments.push ( "--spawn-test" );
	settings.arguments.push ( mode );

	if ( stock::equal ( mode, "sleep" ) )
		settings.arguments.push ( SPAWN_TESTS_SLEEP );

	return settings;

}

void tests::spawn_quotes_hostile_arguments_back_exactly ( check& report ) {

	const char* hostile [ ] = { "", " ", "plain", "two words", "\"", "\"\"", "\\", "\\\\", "a\\", "a\\\\", "a b\\", "a b\\\\", "\\\"", "a\\\"b", "a\\\\\"b", "\"quoted\"", "tab\there", "line\nbreak", "--self-test", "trailing space ", " leading", "caf\xC3\xA9 \xE6\x97\xA5\xE6\x9C\xAC", "%PATH%", "^&|<>", "\"a b\" c", "a\\\\\\b", "end\\\"" };
	int32_t count = static_cast < int32_t > ( sizeof ( hostile ) / sizeof ( hostile [ 0 ] ) );
	os::spawn_settings settings = spawn_self ( "echo" );
	os::process child;

	for ( int32_t i = 0; i < count; i++ )
		settings.arguments.push ( hostile [ i ] );

	report.expect ( child.start ( settings ), "lathe starts itself" );
	report.expect ( child.wait ( SUITE_PATIENCE ), "the echo finishes" );
	report.same ( child.exit_code ( ), 0, "the echo exits cleanly" );

	stock::text got = child.output_text ( );
	int32_t at = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t end = got.find ( "\n", at );
		stock::list < uint8_t > bytes;

		if ( end < 0 ) {

			report.same ( i, count, "every argument came back" );

			return;

		}

		stock::hex_read ( got.get ( ) + at, end - at, bytes );

		stock::text back ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

		if ( back != hostile [ i ] ) {

			stock::writer line;

			line.add ( "argument " ).number ( i ).add ( " came back changed" );
			report.same ( back, hostile [ i ], line.take ( ).get ( ) );

		}

		at = end + 1;

	}

	report.same ( at, got.size ( ), "nothing more came back" );

}

void tests::spawn_captures_a_megabyte_on_both_streams ( check& report ) {

	os::process child;

	report.expect ( child.start ( spawn_self ( "flood" ) ), "lathe starts itself" );
	report.expect ( child.wait ( SUITE_PATIENCE ), "the flood finishes without a deadlock" );
	report.same ( child.output ( ).count ( ), SPAWN_TESTS_FLOOD, "a megabyte on standard output" );
	report.same ( child.error ( ).count ( ), SPAWN_TESTS_FLOOD, "a megabyte on standard error" );

	bool kept = child.output ( ).count ( ) == SPAWN_TESTS_FLOOD && child.error ( ).count ( ) == SPAWN_TESTS_FLOOD;

	for ( int32_t i = 0; i < SPAWN_TESTS_FLOOD && kept; i++ )
		kept = child.output ( ) [ i ] == spawn_pattern ( i, 1 ) && child.error ( ) [ i ] == spawn_pattern ( i, 2 );

	report.expect ( kept, "every byte arrives in order on its own stream" );

}

void tests::spawn_finds_programs_by_name ( check& report ) {

	bool windows = os::system_now ( ) == os::system_kind::WINDOWS;
	const char* script = "@echo %~1 and %~2\r\n";
	stock::text found;
	stock::text before;
	stock::text root;
	os::process run;
	os::spawn_settings settings;

	report.expect ( os::spawn_find_program ( stock::text ( windows ? "cmd" : "sh" ), found ) && found.ends ( windows ? "/cmd.exe" : "/sh" ), "a bare name is looked up on the path" );
	report.expect ( !os::spawn_find_program ( stock::text ( "lathe-no-such-program" ), found ), "a name no folder of the path has is not found" );

	if ( !windows )
		return;

	if ( !report.expect ( os::folder_temp_make ( "lathe spawn", root ) == os::file_error::NONE && os::file_replace ( stock::path_join ( root, "lathe-helper.cmd" ), script, stock::length ( script ) ) == os::file_error::NONE && os::environment_get ( "PATH", before ), "a script is put in a folder" ) )
		return;

	os::environment_set ( "PATH", stock::writer ( ).add ( root ).letter ( ';' ).add ( before ).take ( ).get ( ) );
	settings.program = stock::text ( "lathe-helper" );
	settings.arguments.push ( stock::text ( "C:/a folder/one" ) );
	settings.arguments.push ( stock::text ( "two" ) );
	report.expect ( run.start ( settings ) && run.wait ( ) && run.output_text ( ) == "C:/a folder/one and two\r\n", "a script on the path runs with its arguments whole" );
	settings.arguments [ 1 ] = stock::text ( "two&echo three" );
	report.expect ( !run.start ( settings ), "an argument the script's shell would run is refused" );
	os::environment_set ( "PATH", before.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::spawn_feeds_input_larger_than_the_pipe ( check& report ) {

	os::spawn_settings settings = spawn_self ( "input" );
	os::process child;
	stock::list < char > fed;

	for ( int32_t i = 0; i < 300000; i++ )
		fed.push ( spawn_pattern ( i, 5 ) );

	settings.input = stock::text ( fed.data ( ), fed.count ( ) );
	report.expect ( child.start ( settings ), "lathe starts itself" );
	report.expect ( child.wait ( SUITE_PATIENCE ), "the child reads to the end and finishes" );
	report.same ( child.output ( ).count ( ), fed.count ( ), "every byte comes back" );
	report.expect ( child.output ( ).count ( ) == fed.count ( ) && stock::bytes_equal ( child.output ( ).data ( ), fed.data ( ), fed.count ( ) ), "in order" );
	report.same ( child.error_text ( ), "300000", "the child counted them" );

	os::process empty;

	report.expect ( empty.start ( spawn_self ( "input" ) ), "a child with no input starts" );
	report.expect ( empty.wait ( SUITE_PATIENCE ), "it sees the end of input at once" );
	report.same ( empty.error_text ( ), "0", "and reads nothing" );

}

void tests::spawn_reports_the_exit_code ( check& report ) {

	int32_t codes [ ] = { 0, 1, 42, 200 };

	for ( int32_t code : codes ) {

		os::spawn_settings settings = spawn_self ( "exit" );
		os::process child;
		stock::writer given;

		given.number ( code );
		settings.arguments.push ( given.take ( ) );
		report.expect ( child.start ( settings ), "lathe starts itself" );
		report.expect ( child.wait ( SUITE_PATIENCE ), "the child finishes" );
		report.same ( child.exit_code ( ), code, "the exit code comes back" );
		report.expect ( !child.killed ( ), "the child was not killed" );

	}

}

void tests::spawn_waits_with_a_time_limit_and_kills ( check& report ) {

	os::process child;

	report.expect ( child.start ( spawn_self ( "sleep" ) ), "lathe starts itself" );

	int64_t began = os::clock_now ( );

	report.expect ( !child.wait ( 100000000 ), "a short wait runs out" );

	int64_t waited = os::clock_now ( ) - began;

	report.expect ( waited >= 90000000 && waited < 3000000000ll, "the wait keeps to its limit" );
	report.expect ( !child.wait ( 0 ), "a zero wait returns at once" );
	child.kill ( );
	report.expect ( child.wait ( SUITE_PATIENCE ), "a killed child finishes" );
	report.expect ( child.killed ( ), "it says it was killed" );
	report.same ( child.exit_code ( ), SPAWN_KILLED_CODE, "with the kill code" );
	report.expect ( os::spawn_gone ( child.id ( ), 0 ), "and it is gone" );

}

void tests::spawn_passes_the_folder_and_environment ( check& report ) {

	os::spawn_settings settings = spawn_self ( "folder" );
	os::process child;

	os::folder_program ( settings.folder );
	report.expect ( child.start ( settings ), "lathe starts itself in another folder" );
	report.expect ( child.wait ( SUITE_PATIENCE ), "the child finishes" );
	report.same ( child.output_text ( ), settings.folder.get ( ), "the child runs in the given folder" );

	stock::writer kept;

	kept.add ( "LATHE_SPAWN_KEPT_" ).natural ( os::process_id ( ) );
	os::environment_set ( kept.get ( ), "kept" );

	os::spawn_environment kinds [ ] = { os::spawn_environment::INHERIT, os::spawn_environment::ADD, os::spawn_environment::REPLACE, os::spawn_environment::ADD };
	const char* wanted [ ] = { "LATHE_SPAWN_ADDED!\n=kept\n", "LATHE_SPAWN_ADDED=caf\xC3\xA9\n=kept\n", "LATHE_SPAWN_ADDED=caf\xC3\xA9\n!\n", "LATHE_SPAWN_ADDED=caf\xC3\xA9\n!\n" };

	for ( int32_t i = 0; i < 4; i++ ) {

		os::spawn_settings asked = spawn_self ( "environment" );
		os::process reader;
		stock::writer expected;

		asked.arguments.push ( "LATHE_SPAWN_ADDED" );
		asked.arguments.push ( kept.take ( ) );
		asked.environment_mode = kinds [ i ];
		asked.environment.push ( os::system_now ( ) == os::system_kind::WINDOWS ? "lathe_spawn_added=caf\xC3\xA9" : "LATHE_SPAWN_ADDED=caf\xC3\xA9" );

		if ( i == 3 )
			asked.environment.push ( kept.take ( ) );

		const char* split = wanted [ i ];
		int32_t mark = stock::text ( split ).find ( "\n" ) + 1;

		expected.add ( split, mark ).add ( kept.take ( ) ).add ( split + mark );
		report.expect ( reader.start ( asked ), "lathe starts itself with an environment" );
		report.expect ( reader.wait ( SUITE_PATIENCE ), "the child finishes" );
		report.same ( reader.output_text ( ), expected.get ( ), "the child sees the environment it was given" );

	}

	os::environment_set ( kept.get ( ), nullptr );

}

void tests::spawn_kills_children_when_their_parent_exits ( check& report ) {

	os::process parent;

	report.expect ( parent.start ( spawn_self ( "parent" ) ), "lathe starts itself as a parent" );
	report.expect ( parent.wait ( SUITE_PATIENCE ), "the parent exits" );
	report.same ( parent.exit_code ( ), 0, "after starting its own child" );

	uint32_t grandchild = static_cast < uint32_t > ( spawn_number ( parent.output_text ( ) ) );

	report.expect ( grandchild != 0, "the parent named its child" );
	report.expect ( grandchild != 0 && os::spawn_gone ( grandchild, SUITE_PATIENCE ), "the child did not outlive its parent" );

}

void tests::spawn_runs_many_at_once_on_one_hub ( check& report ) {

	os::spawn_hub hub;
	stock::list < os::process > children;

	for ( int32_t i = 0; i < 12; i++ ) {

		os::spawn_settings settings = spawn_self ( "echo" );
		stock::writer word;

		word.add ( "child " ).number ( i );
		settings.arguments.push ( word.take ( ) );

		os::process& child = children.emplace ( );

		report.expect ( child.start ( settings, &hub ), "a child starts on the shared hub" );

	}

	report.same ( hub.running ( ), 12, "all twelve run at once" );

	int64_t until = os::clock_now ( ) + SUITE_PATIENCE;

	while ( hub.running ( ) > 0 && os::clock_now ( ) < until )
		hub.pump ( 1000000000 );

	report.same ( hub.running ( ), 0, "they all finish" );

	for ( int32_t i = 0; i < children.count ( ); i++ ) {

		stock::writer word;

		word.add ( "child " ).number ( i );

		stock::text hex = stock::hex_write ( word.get ( ), word.size ( ) );
		stock::writer line;

		line.add ( hex ).letter ( '\n' );
		report.same ( children [ i ].output_text ( ), line.get ( ), "each child kept its own output" );
		report.same ( children [ i ].exit_code ( ), 0, "and its own exit code" );

	}

	os::process late;

	report.expect ( late.start ( spawn_self ( "sleep" ), &hub ), "one more starts" );
	hub.close ( );
	report.expect ( late.finished ( ) && late.killed ( ), "closing the hub kills what still runs" );

}

void tests::spawn_fails_cleanly_for_a_missing_program ( check& report ) {

	os::spawn_settings settings;
	os::process child;

	settings.program = "C:/lathe_no_such_folder/missing.exe";
	report.expect ( !child.start ( settings ), "a missing program does not start" );
	report.expect ( !child.started ( ), "and leaves nothing behind" );
	report.expect ( !child.wait ( 0 ), "waiting on it returns at once" );

	settings.program = "";
	report.expect ( !child.start ( settings ), "an empty program does not start" );

	os::program_path ( settings.program );
	settings.folder = "C:/lathe_no_such_folder";
	report.expect ( !child.start ( settings ), "a missing folder does not start" );

}

void tests::spawn_tests ( suite& into ) {

	into.add ( "spawn_quotes_hostile_arguments_back_exactly", spawn_quotes_hostile_arguments_back_exactly );
	into.add ( "spawn_captures_a_megabyte_on_both_streams", spawn_captures_a_megabyte_on_both_streams );
	into.add ( "spawn_finds_programs_by_name", spawn_finds_programs_by_name );
	into.add ( "spawn_feeds_input_larger_than_the_pipe", spawn_feeds_input_larger_than_the_pipe );
	into.add ( "spawn_reports_the_exit_code", spawn_reports_the_exit_code );
	into.add ( "spawn_waits_with_a_time_limit_and_kills", spawn_waits_with_a_time_limit_and_kills );
	into.add ( "spawn_passes_the_folder_and_environment", spawn_passes_the_folder_and_environment );
	into.add ( "spawn_kills_children_when_their_parent_exits", spawn_kills_children_when_their_parent_exits );
	into.add ( "spawn_runs_many_at_once_on_one_hub", spawn_runs_many_at_once_on_one_hub );
	into.add ( "spawn_fails_cleanly_for_a_missing_program", spawn_fails_cleanly_for_a_missing_program );

}