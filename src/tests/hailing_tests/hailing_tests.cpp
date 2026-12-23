#include "tests/hailing_tests/hailing_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/network/steady/steady.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#if defined ( __linux__ )
#include "os/linux/files/files.h"
#include "os/linux/kernel/kernel.h"
#endif

tests::hail_bench::~hail_bench ( ) {

	program::hailing_close ( door );

	if ( !folder.empty ( ) )
		os::folder_remove_tree ( folder );

}

bool tests::hail_bench_start ( hail_bench& bench, check& report ) {

	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-hailing", bench.folder ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	shell_bench_start ( bench.shell );
	shell_bench_open ( bench.shell );

	if ( !report.expect ( program::hailing_open ( bench.door, stock::path_join ( bench.folder, "open" ), stock::text ( "/games/yard.project" ), why ), "the editor listens" ) )
		return false;

	program::hailing_find ( stock::path_join ( bench.folder, "open" ), bench.open );

	return report.expect ( bench.open.count ( ) == 1 && bench.open [ 0 ].project == "/games/yard.project" && bench.open [ 0 ].port == bench.door.place.port, "and its note says where, and which project it has open" );

}

workshop::action_result tests::hail_bench_answer ( void* given, const stock::text& line ) {

	hail_bench& bench = *static_cast < hail_bench* > ( given );

	bench.ran++;

	return workshop::shell_act ( bench.shell.made, line.get ( ) );

}

void tests::hail_bench_work ( void* given ) {

	hail_asking& asking = *static_cast < hail_asking* > ( given );

	asking.reached = program::hailing_ask ( asking.editor, asking.line, asking.said );
	asking.done.store ( 1 );

}

bool tests::hail_bench_ask ( hail_bench& bench, hail_asking& asking ) {

	os::thread asker;
	int64_t until = os::clock_now ( ) + HAILING_TESTS_PATIENCE;

	if ( !asker.start ( hail_bench_work, &asking ) )
		return false;

	while ( asking.done.load ( ) == 0 && os::clock_now ( ) < until ) {

		program::hailing_poll ( bench.door, os::clock_now ( ), hail_bench_answer, &bench );
		os::clock_rest_until ( os::clock_now ( ) + HAILING_TESTS_PAUSE );

	}

	if ( asking.done.load ( ) == 0 )
		program::hailing_close ( bench.door );

	return asker.join ( ) && asking.reached;

}

void tests::hailing_runs_an_action_in_the_open_editor ( check& report ) {

	hail_bench bench;
	hail_asking makes;
	hail_asking wrong;

	if ( !hail_bench_start ( bench, report ) )
		return;

	int32_t steps = bench.shell.doc.steps.count ( );

	makes.editor = wrong.editor = bench.open [ 0 ];
	makes.line = stock::text ( "entity_create" );
	wrong.line = stock::text ( "entity_create parent=@77" );

	report.expect ( hail_bench_ask ( bench, makes ) && makes.said.fine && makes.said.value.starts ( "@" ), "a command from another program makes an entity and tells its id" );

	world::entity made = workshop::journal_entity ( bench.shell.doc, workshop::actions_id ( makes.said.value.get ( ) ) );

	report.expect ( made.valid ( ) && bench.shell.doc.steps.count ( ) == steps + 1 && bench.shell.made.selected == workshop::actions_id ( makes.said.value.get ( ) ), "the entity is in the open scene as one undo step, and selected" );
	report.expect ( hail_bench_ask ( bench, wrong ) && !wrong.said.fine && !wrong.said.message.empty ( ) && bench.shell.doc.steps.count ( ) == steps + 1, "a command the editor refuses comes back with the reason and changes nothing" );
	program::hailing_poll ( bench.door, os::clock_now ( ), hail_bench_answer, &bench );
	report.expect ( bench.door.clients.count ( ) == 0, "nobody is left waiting" );

}

void tests::hailing_turns_away_who_lacks_the_key ( check& report ) {

	hail_bench bench;
	hail_asking stranger;
	hail_asking friendly;

	if ( !hail_bench_start ( bench, report ) )
		return;

	stranger.editor = friendly.editor = bench.open [ 0 ];
	stranger.line = friendly.line = stock::text ( "entity_create" );

	stock::writer other;

	other.add ( stranger.editor.key.get ( ), HAILING_KEY_LETTERS - 1 ).letter ( stranger.editor.key.ends ( "0" ) ? '1' : '0' );
	stranger.editor.key = other.take ( );
	report.expect ( !hail_bench_ask ( bench, stranger ) && bench.ran == 0, "one wrong letter in the key and nothing runs" );

	os::tcp_socket noise;
	stock::writer junk;

	junk.repeat ( 'x', HAILING_ASK * 4 );
	report.expect ( os::steady_connect ( noise, os::address_loopback ( os::address_family::V4, bench.door.place.port ), HAILING_REACH ) == os::socket_error::NONE, "a program that knows nothing connects" );
	os::steady_send ( noise, junk.get ( ), junk.size ( ), HAILING_REACH );

	int64_t until = os::clock_now ( ) + HAILING_TESTS_PATIENCE;
	bool came = false;

	while ( ( !came || bench.door.clients.count ( ) > 0 ) && os::clock_now ( ) < until ) {

		program::hailing_welcome ( bench.door, os::clock_now ( ) );
		came = came || bench.door.clients.count ( ) > 0;
		program::hailing_poll ( bench.door, os::clock_now ( ), hail_bench_answer, &bench );

	}

	os::tcp_close ( noise );
	report.expect ( came && bench.door.clients.count ( ) == 0 && bench.ran == 0, "and is sent off" );
	report.expect ( hail_bench_ask ( bench, friendly ) && friendly.said.fine && bench.ran == 1, "who has the key is still heard" );

#if defined ( __linux__ )

	os::linux_file_facts facts = { };

	os::linux_call ( LINUX_CALL_NEWFSTATAT, LINUX_AT_HERE, bench.door.note.get ( ), &facts, 0 );
	report.expect ( static_cast < int32_t > ( facts.mode & 0777u ) == 0600, "only the owner may read the note with the key" );

#endif

}

void tests::hailing_lists_editors_while_they_are_open ( check& report ) {

	hail_bench bench;
	program::hail_door second;
	stock::text why;

	if ( !hail_bench_start ( bench, report ) )
		return;

	stock::text folder = stock::path_join ( bench.folder, "open" );

	report.expect ( program::hailing_open ( second, folder, stock::text ( ), why ), "a second editor opens with no project" );
	program::hailing_find ( folder, bench.open );
	report.expect ( bench.open.count ( ) == 2, "both are found" );

	program::hailing_project ( second, stock::text ( "/games/maze.project" ) );
	program::hailing_find ( folder, bench.open );

	bool maze = false;

	for ( const program::hail_editor& one : bench.open )
		maze = maze || one.project == "/games/maze.project";

	report.expect ( maze, "opening a project there shows in its note" );
	program::hailing_close ( second );
	program::hailing_find ( folder, bench.open );
	report.expect ( bench.open.count ( ) == 1, "a closed editor leaves no note" );

	const char* broken = "lathe editor 1\n99999\nkey\n\n";

	os::file_save ( stock::path_join ( folder, "broken" HAILING_ENDING ), broken, stock::length ( broken ) );
	program::hailing_find ( folder, bench.open );
	report.expect ( bench.open.count ( ) == 1, "a damaged note is passed over" );

}

void tests::hailing_picks_the_editor_of_a_project ( check& report ) {

	hail_bench bench;
	program::hail_door gone;
	program::hail_editor picked;
	stock::list < program::hail_editor > left;
	stock::text why;

	if ( !hail_bench_start ( bench, report ) )
		return;

	stock::text folder = stock::path_join ( bench.folder, "gone" );

	program::hailing_open ( gone, folder, stock::text ( "/games/old.project" ), why );
	program::hailing_find ( folder, left );
	program::hailing_close ( gone );

	if ( !report.expect ( left.count ( ) == 1 && os::file_save ( left [ 0 ].note, "left", 4 ) == os::file_error::NONE, "an editor ends and leaves its note behind" ) )
		return;

	report.expect ( !program::hailing_pick ( left, stock::text ( ), picked, why ) && why == "no editor is open" && !os::file_exists ( left [ 0 ].note ), "it is not picked, and its note is cleared away" );
	report.expect ( program::hailing_pick ( bench.open, stock::text ( ), picked, why ) && picked.key == bench.door.key, "the only editor open is picked, even while it is too busy to answer" );
	report.expect ( program::hailing_pick ( bench.open, stock::text ( "/games/yard.project" ), picked, why ) && picked.key == bench.door.key, "and so is the one with the project asked for" );
	report.expect ( !program::hailing_pick ( bench.open, stock::text ( "/games/maze.project" ), picked, why ) && why == "no editor has /games/maze.project open", "a project nobody has open is named in the refusal" );

}

void tests::hailing_tests ( suite& into ) {

	into.add ( "hailing_runs_an_action_in_the_open_editor", hailing_runs_an_action_in_the_open_editor );
	into.add ( "hailing_turns_away_who_lacks_the_key", hailing_turns_away_who_lacks_the_key );
	into.add ( "hailing_lists_editors_while_they_are_open", hailing_lists_editors_while_they_are_open );
	into.add ( "hailing_picks_the_editor_of_a_project", hailing_picks_the_editor_of_a_project );

}