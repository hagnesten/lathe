#include "tests/assisting_tests/assisting_tests.h"
#include "tests/sharing_tests/sharing_tests.h"
#include "workshop/assisting/assisting.h"
#include "workshop/project/project.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/formats/json/json.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::the_command_of_an_assistant_is_cut_into_words ( check& report ) {

	stock::list < stock::text > words;
	stock::text why;

	report.expect ( workshop::assisting_words ( stock::text ( "  \"C:/My Tools/helper.exe\"  -p --config={tools} \"\" " ), stock::text ( "C:/a game/tools.json" ), words, why ) && words.count ( ) == 4 && words [ 0 ] == "C:/My Tools/helper.exe" && words [ 1 ] == "-p" && words [ 2 ] == "--config=C:/a game/tools.json" && words [ 3 ].empty ( ), "quotes hold spaces together, and the tools file takes its place" );
	report.expect ( workshop::assisting_words ( stock::text ( " " ), stock::text ( ), words, why ) && words.empty ( ), "blanks are no command" );
	report.expect ( !workshop::assisting_words ( stock::text ( "helper \"one" ), stock::text ( ), words, why ) && !why.empty ( ), "a quote that does not end is refused" );

}

void tests::an_assistant_is_told_how_to_reach_the_tools ( check& report ) {

	stock::text made = workshop::assisting_tools ( stock::text ( "C:/lathe/lathe.com" ), stock::text ( "C:/games/kite \"2\"/kite.project" ), stock::text ( "127.0.0.1:5000/AAAA-BBBB-CCCC" ) );

	report.expect ( made.find ( "\"mcpServers\"" ) >= 0 && made.find ( "\"C:/lathe/lathe.com\"" ) >= 0 && made.find ( "\"C:/games/kite \\\"2\\\"/kite.project\"" ) >= 0 && made.find ( "\"127.0.0.1:5000/AAAA-BBBB-CCCC\"" ) >= 0, "the file names Lathe, the project and the invitation, with quotes escaped" );

	stock::json_document read;

	report.expect ( stock::json_read ( made.get ( ), made.size ( ), read ), "and is JSON" );

	journal_bench bench;
	workshop::action_context at;

	journal_bench_start ( bench );
	bench.doc.name = stock::text ( "C:/games/kite/level.scene" );
	at.doc = &bench.doc;

	uint64_t id = workshop::journal_create ( bench.doc );

	at.selection.push ( id );
	at.selection.push ( id + 1 );

	stock::text asked = workshop::assisting_request ( at, stock::text ( "Move this up" ) );
	stock::text number = stock::writer ( ).add ( " @" ).natural ( id ).letter ( '\n' ).take ( );

	report.expect ( asked.starts ( "Move this up\n" ) && asked.find ( "level.scene" ) > 0 && asked.ends ( number.get ( ) ) && asked.find ( "Selected" ) == asked.find_last ( 'S' ), "a request is followed by the scene and each selected entity that is there" );

}

void tests::a_welcomed_tool_edits_without_being_let_in ( check& report ) {

	sharing_bench bench;

	if ( !sharing_open ( bench, 0, report ) )
		return;

	workshop::share_session& host = bench.editors [ 0 ].session;
	stock::text invite;
	stock::text why;

	report.expect ( workshop::sharing_welcome ( host, invite ) && !( invite == workshop::sharing_invite ( host ) ), "a tool gets an invitation of its own" );

	for ( int32_t i = 1; i < 3; i++ ) {

		workshop::share_opening how;

		how.name = stock::text ( i == 1 ? "Agent" : "Mallory" );
		how.hub = &bench.hub;
		how.entropy = sharing_entropy;
		how.seed = static_cast < uint64_t > ( i + 1 );
		journal_bench_start ( bench.editors [ i ].scene );
		workshop::sharing_join ( bench.editors [ i ].session, bench.editors [ i ].scene.doc, invite.get ( ), how, bench.now, why );
		sharing_play ( bench, 0.5 );

	}

	report.expect ( bench.editors [ 1 ].session.state == workshop::share_state::OPEN && bench.editors [ 1 ].session.editing && host.welcomed == host.people [ 0 ].id, "with it the tool is let in to edit at once" );
	report.expect ( bench.editors [ 2 ].session.state == workshop::share_state::OFF && bench.editors [ 2 ].session.ended == workshop::share_refusal::SECRET, "and nobody can use it a second time" );

	uint64_t made = workshop::journal_create ( bench.editors [ 1 ].scene.doc );

	sharing_play ( bench, 0.3 );
	report.expect ( workshop::journal_entity ( bench.editors [ 0 ].scene.doc, made ).valid ( ), "what the tool makes is in the open scene" );
	workshop::journal_undo ( bench.editors [ 0 ].scene.doc );
	sharing_play ( bench, 0.3 );
	report.expect ( !workshop::journal_entity ( bench.editors [ 0 ].scene.doc, made ).valid ( ) && !workshop::journal_entity ( bench.editors [ 1 ].scene.doc, made ).valid ( ) && sharing_agree ( bench, 2 ), "and undo in the editor that asked takes it back for both" );
	workshop::sharing_welcome_end ( host, bench.now );
	sharing_play ( bench, 1.0 );
	report.expect ( host.people.empty ( ) && host.state == workshop::share_state::OPEN && bench.editors [ 1 ].session.state == workshop::share_state::OFF, "when its work ends the tool is taken out and sharing goes on" );
	workshop::sharing_welcome ( host, invite );
	workshop::sharing_welcome_end ( host, bench.now );

	workshop::share_opening late;

	late.name = stock::text ( "Late" );
	late.hub = &bench.hub;
	late.entropy = sharing_entropy;
	late.seed = 9;
	workshop::sharing_join ( bench.editors [ 1 ].session, bench.editors [ 1 ].scene.doc, invite.get ( ), late, bench.now, why );
	sharing_play ( bench, 0.5 );
	report.expect ( bench.editors [ 1 ].session.ended == workshop::share_refusal::SECRET, "an invitation nobody used ends with the work it was for" );

}

void tests::an_assistant_answers_and_leaves_nothing_behind ( check& report ) {

	journal_bench bench;
	workshop::share_session sharing;
	workshop::assistant_session assistant;
	workshop::dock_layout layout;
	workshop::action_context at;
	workshop::action_registry registry;
	workshop::project game;
	stock::text root;
	stock::text lathe;

	if ( !report.expect ( os::folder_temp_make ( "lathe-assistant", root ) == os::file_error::NONE && os::program_path ( lathe ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	workshop::actions_builtin ( registry );
	journal_bench_start ( bench );
	bench.doc.name = stock::path_join ( root, "level.scene" );
	game.file = stock::path_join ( root, "kite.project" );
	at.doc = &bench.doc;
	at.game = &game;
	at.sharing = &sharing;
	at.assistant = &assistant;
	at.layout = &layout;
	assistant.file = stock::path_join ( root, "settings/assistant.lines" );
	report.expect ( !workshop::actions_command ( registry, at, "assistant_ask request=Hello" ).fine && sharing.state == workshop::share_state::OFF, "without a program nothing is asked or shared" );

	stock::text version = stock::writer ( ).letter ( '"' ).add ( lathe ).add ( "\" --version" ).take ( );
	stock::text wrong = stock::writer ( ).letter ( '"' ).add ( lathe ).add ( "\" build" ).take ( );

	report.expect ( workshop::actions_command ( registry, at, stock::writer ( ).add ( "assistant_command command=" ).add ( workshop::actions_quoted ( version ) ).take ( ).get ( ) ).fine, "a program is named" );

	workshop::assistant_session again;

	again.file = assistant.file;
	workshop::assisting_read ( again );
	report.expect ( again.command == version, "and is known the next time the editor opens" );

	stock::text tools = stock::path_join ( root, ASSISTING_TOOLS );

	report.expect ( workshop::actions_command ( registry, at, "assistant_ask request=\"Which version is this?\"" ).fine && os::file_exists ( tools ) && sharing.state == workshop::share_state::OPEN, "asking shares the scene on this computer and writes the tools file" );
	report.expect ( !workshop::actions_command ( registry, at, "assistant_ask request=Again" ).fine, "one request is worked on at a time" );

	int64_t until = os::clock_now ( ) + ASSISTING_TEST_WAIT;

	while ( assistant.run.started ( ) && os::clock_now ( ) < until )
		workshop::assisting_update ( assistant, sharing, os::clock_now ( ) );

	report.expect ( assistant.lines.count ( ) == 2 && assistant.lines [ 0 ].voice == workshop::assistant_voice::ASKED && assistant.lines [ 1 ].voice == workshop::assistant_voice::SAID && assistant.lines [ 1 ].words.find ( "." ) > 0, "what the program writes is its answer" );
	report.expect ( !os::file_exists ( tools ) && sharing.state == workshop::share_state::OFF, "and the tools file and the sharing end with it" );
	assistant.command = wrong;
	workshop::actions_command ( registry, at, "assistant_ask request=Fail" );
	until = os::clock_now ( ) + ASSISTING_TEST_WAIT;

	while ( assistant.run.started ( ) && os::clock_now ( ) < until )
		workshop::assisting_update ( assistant, sharing, os::clock_now ( ) );

	report.expect ( assistant.lines.back ( ).voice == workshop::assistant_voice::FAILED && assistant.lines.back ( ).words.find ( "ended with code 2" ) > 0, "a program that fails says so" );
	assistant.command = stock::text ( "lathe-no-such-program" );
	report.expect ( !workshop::actions_command ( registry, at, "assistant_ask request=Nobody" ).fine && !os::file_exists ( tools ) && sharing.state == workshop::share_state::OFF, "and one that is not there leaves nothing open" );
	os::folder_remove_tree ( root );

}

void tests::assisting_tests ( suite& into ) {

	into.add ( "the_command_of_an_assistant_is_cut_into_words", the_command_of_an_assistant_is_cut_into_words );
	into.add ( "an_assistant_is_told_how_to_reach_the_tools", an_assistant_is_told_how_to_reach_the_tools );
	into.add ( "a_welcomed_tool_edits_without_being_let_in", a_welcomed_tool_edits_without_being_let_in );
	into.add ( "an_assistant_answers_and_leaves_nothing_behind", an_assistant_answers_and_leaves_nothing_behind );

}