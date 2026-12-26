#include "workshop/testing/testing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "workshop/bindings/bindings.h"
#include "workshop/browsing/browsing.h"
#include "workshop/calling/calling.h"
#include "workshop/playing/playing.h"
#include "workshop/project/project.h"

void workshop::testing_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "test_run",
			.title = "Run tests",
			.shape = gui::glyph::CHECK,
			.description = "Runs the tests in the game's code, each in a world of its own that starts empty or with the scene the test names, and says which failed and why. In the editor's window they run one after another and the Tests view shows them as they finish; wait=true answers when all are done.",
			.menu = "Game/Code/Run tests",
			.keywords = "test tests unit play check verify suite",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT | ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = testing_run,
			.arguments = {
				{ .name = "only", .tip = "Only tests whose name or title has this in it" },
				{ .name = "failed", .kind = argument_kind::TRUTH, .tip = "true to run only those that failed last time", .fallback = "false" },
				{ .name = "wait", .kind = argument_kind::TRUTH, .tip = "true to answer when all are done", .fallback = "false" }
			}
		},
		{
			.name = "test_stop",
			.title = "Stop tests",
			.shape = gui::glyph::STOP,
			.description = "Leaves out the tests that have not started yet.",
			.keywords = "test cancel end",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = testing_stop
		},
		{
			.name = "test_list",
			.title = "List tests",
			.description = "Returns every test in the game's code, one on a line: whether it passed, its name and its title, with what failed and where on the lines below it.",
			.keywords = "test results status",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = testing_list,
			.arguments = { { .name = "only", .tip = "Only tests whose name or title has this in it" } }
		},
		{
			.name = "test_report",
			.title = "Save test report",
			.shape = gui::glyph::SAVE,
			.description = "Writes the results of the last run as a JUnit XML file, which build servers read.",
			.keywords = "test junit xml results export",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = testing_report,
			.arguments = { { .name = "path", .tip = "The file to write, from the project's folder", .required = true } }
		},
		{
			.name = "test_picture",
			.title = "Show test picture",
			.shape = gui::glyph::LAYERS,
			.description = "Shows the picture a test keeps beside the one it drew last, in the File Viewer, or where they differ. An assistant gets the picture back.",
			.keywords = "test picture screenshot difference compare golden reference",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = testing_picture,
			.arguments = {
				{ .name = "only", .tip = "The test's name", .required = true },
				{ .name = "picture", .tip = "The picture's name in the test; the first that differs when left out" },
				{ .name = "difference", .kind = argument_kind::TRUTH, .tip = "true for the picture of where the two differ", .fallback = "false" }
			}
		},
		{
			.name = "test_accept",
			.title = "Accept test pictures",
			.shape = gui::glyph::CHECK,
			.description = "Keeps what tests drew last as the pictures to compare with from now on, for those that differ or have none kept.",
			.keywords = "test picture screenshot approve update golden reference",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = testing_accept,
			.arguments = {
				{ .name = "only", .tip = "Only tests whose name or title has this in it" },
				{ .name = "picture", .tip = "Only the picture of this name" }
			}
		}
	};

	actions_rows ( registry, rows );

}

void workshop::testing_follow ( testing_state& state, const stock::list < code::module_entry >& modules ) {

	bool same = state.modules.count ( ) == modules.count ( );

	for ( int32_t i = 0; same && i < modules.count ( ); i++ )
		same = state.modules [ i ] == modules [ i ];

	if ( same )
		return;

	state.modules = modules;
	state.problem = stock::text ( );

	if ( !match::trials_gather ( modules, state.tests, state.problem ) )
		state.tests.clear ( );

}

bool workshop::testing_ready ( action_context& at, match::trial_wish& wish, stock::text& why ) {

	playing_sounds ( at );
	playing_freshen ( *at.doc, *at.game );

	if ( !bindings_play ( at.game, *at.play, why ) )
		return false;

	wish.files = at.doc->in;
	wish.like = at.play;
	wish.modules = at.modules;
	wish.tags = at.game->tags;
	wish.rules = at.game->online;
	wish.root = browsing_root ( *at.game );
	wish.width = static_cast < float > ( at.game->width );
	wish.height = static_cast < float > ( at.game->height );
	playing_dress ( at.play->stage, at.game );

	return true;

}

bool workshop::testing_next ( action_context& at, testing_state& state ) {

	for ( match::trial_result& one : state.tests ) {

		if ( one.state != match::trial_state::WAITING )
			continue;

		match::trial_wish wish;

		if ( testing_ready ( at, wish, state.problem ) ) {

			match::trials_run ( wish, one );

			return true;

		}

		for ( match::trial_result& other : state.tests )
			if ( other.state == match::trial_state::WAITING )
				other.state = match::trial_state::FRESH;

	}

	return false;

}

workshop::testing_sum workshop::testing_count ( const testing_state& state ) {

	testing_sum sum;

	for ( const match::trial_result& one : state.tests ) {

		sum.passed += one.state == match::trial_state::PASSED ? 1 : 0;
		sum.failed += one.state == match::trial_state::FAILED ? 1 : 0;
		sum.waiting += one.state == match::trial_state::WAITING ? 1 : 0;
		sum.took += one.took;

	}

	return sum;

}

stock::text workshop::testing_said ( const testing_sum& sum ) {

	return stock::writer ( ).number ( sum.passed ).add ( " passed, " ).number ( sum.failed ).add ( " failed" ).take ( );

}

const char* workshop::testing_state_name ( match::trial_state state ) {

	const char* names [ 4 ] = { "not run", "waiting", "passed", "failed" };

	return names [ static_cast < int32_t > ( state ) % 4 ];

}

stock::text workshop::testing_place ( const match::trial_fault& one ) {

	return stock::writer ( ).add ( one.file ).letter ( '(' ).number ( one.line ).letter ( ')' ).take ( );

}

void workshop::testing_write ( const testing_state& state, const stock::text& wanted, stock::writer& out ) {

	for ( const match::trial_result& one : state.tests ) {

		if ( !match::trials_named ( one, wanted ) )
			continue;

		out.add ( testing_state_name ( one.state ) ).letter ( ' ' ).add ( one.of.name ).letter ( ' ' );
		out.letter ( '"' ).add ( one.of.title ).letter ( '"' );

		if ( one.state == match::trial_state::PASSED || one.state == match::trial_state::FAILED )
			out.add ( ", " ).number ( one.ticks ).add ( one.ticks == 1 ? " tick in " : " ticks in " ).number ( one.took / 1000000 ).add ( " ms" );

		out.letter ( '\n' );

		for ( const match::trial_fault& fault : one.faults )
			out.add ( "  " ).add ( testing_place ( fault ) ).add ( ": " ).add ( fault.words ).add ( ", on tick " ).number ( fault.tick ).letter ( '\n' );

	}

}

void workshop::testing_escape ( const stock::text& words, stock::writer& out ) {

	for ( int32_t i = 0; i < words.size ( ); i++ ) {

		char letter = words [ i ];

		switch ( letter ) {

			case '&': out.add ( "&amp;" ); break;
			case '<': out.add ( "&lt;" ); break;
			case '>': out.add ( "&gt;" ); break;
			case '"': out.add ( "&quot;" ); break;
			default: out.letter ( static_cast < uint8_t > ( letter ) < ' ' ? ' ' : letter );

		}

	}

}

void workshop::testing_xml ( const testing_state& state, const char* suite, stock::writer& out ) {

	testing_sum sum = testing_count ( state );
	int32_t left = state.tests.count ( ) - sum.passed - sum.failed;

	out.add ( "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<testsuite name=\"" );
	testing_escape ( stock::text ( suite ), out );
	out.add ( "\" tests=\"" ).number ( state.tests.count ( ) ).add ( "\" failures=\"" ).number ( sum.failed );
	out.add ( "\" skipped=\"" ).number ( left ).add ( "\" time=\"" ).real ( static_cast < double > ( sum.took / 1000000 ) / 1000.0 ).add ( "\">\n" );

	for ( const match::trial_result& one : state.tests ) {

		out.add ( "  <testcase classname=\"" );
		testing_escape ( one.of.name, out );
		out.add ( "\" name=\"" );
		testing_escape ( one.of.title, out );
		out.add ( "\" time=\"" ).real ( static_cast < double > ( one.took / 1000000 ) / 1000.0 ).add ( "\">\n" );

		if ( one.state == match::trial_state::FRESH || one.state == match::trial_state::WAITING )
			out.add ( "    <skipped/>\n" );

		for ( const match::trial_fault& fault : one.faults ) {

			out.add ( "    <failure message=\"" );
			testing_escape ( fault.words, out );
			out.add ( "\">" );
			testing_escape ( testing_place ( fault ), out );
			out.add ( " on tick " ).number ( fault.tick ).add ( "</failure>\n" );

		}

		out.add ( "  </testcase>\n" );

	}

	out.add ( "</testsuite>\n" );

}

bool workshop::testing_run ( action_context& at, const action_values& given, action_result& out ) {

	testing_state& state = *at.testing;
	stock::text only ( given.get ( "only" ) ? given.get ( "only" ) : "" );
	bool failed = stock::text ( given.get ( "failed" ) ) == "true";
	bool wait = !at.layout || stock::text ( given.get ( "wait" ) ) == "true";
	stock::list < int32_t > asked;

	testing_follow ( state, *at.modules );

	for ( int32_t i = 0; i < state.tests.count ( ); i++ ) {

		match::trial_result& one = state.tests [ i ];

		if ( !match::trials_named ( one, only ) || ( failed && one.state != match::trial_state::FAILED ) )
			continue;

		one.state = match::trial_state::WAITING;
		asked.push ( i );

	}

	if ( asked.empty ( ) ) {

		out.message = !state.problem.empty ( ) ? state.problem : stock::text ( state.tests.empty ( ) ? "the game's code has no tests; mark a function with lathe::test" : "no test matches" );

		return false;

	}

	if ( !wait ) {

		out.message = stock::writer ( ).add ( "running " ).number ( asked.count ( ) ).add ( asked.count ( ) == 1 ? " test" : " tests" ).add ( "; the Tests view shows them as they finish" ).take ( );

		return true;

	}

	while ( testing_next ( at, state ) )
		continue;

	testing_state ran;
	stock::writer lines;

	for ( int32_t which : asked )
		ran.tests.push ( state.tests [ which ] );

	testing_sum sum = testing_count ( ran );

	testing_write ( ran, stock::text ( ), lines );
	out.value = lines.take ( );
	out.message = state.problem.empty ( ) ? testing_said ( sum ) : state.problem;

	return state.problem.empty ( ) && sum.failed == 0;

}

bool workshop::testing_stop ( action_context& at, const action_values& given, action_result& out ) {

	int32_t left = 0;

	for ( int32_t i = 0; i < at.testing->tests.count ( ); i++ ) {

		match::trial_result& one = at.testing->tests [ i ];

		if ( one.state != match::trial_state::WAITING )
			continue;

		one.state = match::trial_state::FRESH;
		left++;

	}

	out.message = stock::writer ( ).number ( left ).add ( left == 1 ? " test left out" : " tests left out" ).take ( );

	return true;

}

bool workshop::testing_list ( action_context& at, const action_values& given, action_result& out ) {

	testing_state& state = *at.testing;
	stock::writer lines;

	testing_follow ( state, *at.modules );
	testing_write ( state, stock::text ( given.get ( "only" ) ? given.get ( "only" ) : "" ), lines );
	out.value = lines.take ( );
	out.message = state.problem.empty ( ) ? stock::writer ( ).number ( state.tests.count ( ) ).add ( state.tests.count ( ) == 1 ? " test" : " tests" ).take ( ) : state.problem;

	return state.problem.empty ( );

}

const match::trial_picture* workshop::testing_pictured ( const testing_state& state, const stock::text& only, const stock::text& title ) {

	const match::trial_picture* found = nullptr;

	for ( const match::trial_result& one : state.tests )
		for ( const match::trial_picture& shot : one.pictures )
			if ( one.of.name == only && ( title.empty ( ) ? !found || ( found->fine && !shot.fine ) : shot.title == title ) )
				found = &shot;

	return found;

}

bool workshop::testing_picture ( action_context& at, const action_values& given, action_result& out ) {

	const match::trial_picture* shot = testing_pictured ( *at.testing, stock::text ( given.get ( "only" ) ), stock::text ( given.get ( "picture" ) ? given.get ( "picture" ) : "" ) );
	bool marked = stock::text ( given.get ( "difference" ) ) == "true";

	if ( !shot || ( marked && !os::file_exists ( browsing_place ( *at.game, shot->marked ) ) ) ) {

		out.message = stock::text ( !shot ? "the test has drawn no such picture; run it first" : "there is no picture of a difference" );

		return false;

	}

	stock::text first = marked ? shot->marked : shot->fresh ? shot->made : shot->kept;
	bool beside = !marked && !shot->fresh;

	out.value = beside ? stock::writer ( ).add ( shot->kept ).letter ( '\n' ).add ( shot->made ).take ( ) : first;
	out.message = stock::writer ( ).add ( shot->title ).add ( marked ? ": where it differs" : beside ? ": the kept picture and the new one" : ": the new picture; none is kept yet" ).take ( );

	if ( at.layout && at.registry ) {

		action_result shown = actions_command ( *at.registry, at, action_line ( "content_look" ).text ( "path", first ).take ( ).get ( ) );

		if ( shown.fine && beside )
			shown = actions_command ( *at.registry, at, action_line ( "content_compare" ).text ( "path", shot->made ).take ( ).get ( ) );

		if ( !shown.fine )
			out.message = shown.message;

		return shown.fine;

	}

	return os::file_load ( browsing_place ( *at.game, beside ? shot->made : first ), out.picture ) == os::file_error::NONE;

}

bool workshop::testing_accept ( action_context& at, const action_values& given, action_result& out ) {

	stock::text only ( given.get ( "only" ) ? given.get ( "only" ) : "" );
	stock::text title ( given.get ( "picture" ) ? given.get ( "picture" ) : "" );
	int32_t accepted = 0;

	for ( match::trial_result& one : at.testing->tests )
		if ( match::trials_named ( one, only ) && !match::trials_accept ( browsing_root ( *at.game ), one, title, accepted, out.message ) )
			return false;

	out.message = accepted == 0 ? stock::text ( "no picture waits to be accepted" ) : stock::writer ( ).number ( accepted ).add ( accepted == 1 ? " picture is" : " pictures are" ).add ( " kept from now on" ).take ( );

	return accepted > 0;

}

bool workshop::testing_report ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = browsing_place ( *at.game, stock::text ( given.get ( "path" ) ) );
	stock::writer written;

	testing_sum sum = testing_count ( *at.testing );

	if ( sum.passed + sum.failed == 0 ) {

		out.message = stock::text ( "no tests have run" );

		return false;

	}

	testing_xml ( *at.testing, at.game->name.get ( ), written );

	if ( os::folder_ready ( stock::path_parent ( path ) ) && os::file_replace ( path, written.get ( ), written.size ( ) ) == os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "wrote " ).add ( path ).take ( );

		return true;

	}

	out.message = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}