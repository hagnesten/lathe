#include "tests/panes_tests/panes_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "workshop/views/code/code.h"
#include "workshop/views/errors/errors.h"
#include "workshop/views/output/output.h"
#include "workshop/browsing/browsing.h"
#include "workshop/committing/committing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/views/order/order.h"

void tests::panes_settle ( workshop::shell& made ) {

	int64_t until = os::clock_now ( ) + PANES_SETTLE;

	for ( int32_t round = 0; round < 2; round++ ) {

		while ( ( made.changes.job_kind != VERSIONING_JOB_NONE || !made.changes.queue.empty ( ) ) && os::clock_now ( ) < until ) {

			workshop::versioning_poll ( made.changes );
			os::clock_rest ( 2000000 );

		}

		shell_frame_at ( made, nullptr, false );

	}

}

bool tests::panes_git ( check& report, workshop::changes_state& state, const char* first, const char* second, const char* third, const char* fourth ) {

	stock::list < stock::text > arguments;
	stock::text said;
	stock::text why;

	workshop::versioning_words ( arguments, first, second, third, fourth );

	int32_t code = 0;
	workshop::git_end ended = workshop::versioning_ask ( state, arguments, said, why, SUITE_PATIENCE, &code );

	return report.expect ( ended == workshop::git_end::FINE, stock::writer ( ).add ( "git " ).add ( first ).add ( " ended with code " ).number ( code ).add ( ": " ).add ( why ).take ( ).get ( ) );

}

void tests::referencing_finds_names_outside_comments_and_text ( check& report ) {

	stock::list < stock::text > lines;
	stock::list < workshop::reference_hit > hits;

	lines.push ( stock::text ( "struct speed { float speed = 1.0f; };" ) );
	lines.push ( stock::text ( "// speed in a comment" ) );
	lines.push ( stock::text ( "const char* said = \"speed in text\";" ) );
	lines.push ( stock::text ( "float top_speed = speed_of ( 2 ) + who.speed;" ) );
	lines.push ( stock::text ( "/* speed" ) );
	lines.push ( stock::text ( "   speed */ int x = speed;" ) );
	lines.push ( stock::text ( "#if 0" ) );
	lines.push ( stock::text ( "int speed = 0;" ) );
	lines.push ( stock::text ( "#endif" ) );

	int32_t found = workshop::referencing_find_in ( stock::text ( "a.cpp" ), lines, stock::text ( "speed" ), hits );

	report.expect ( found == 4 && hits.count ( ) == 4, "whole names only, outside comments, text and code left out by #if 0" );
	report.expect ( hits.count ( ) == 4 && hits [ 0 ].line == 1 && hits [ 0 ].column == 8 && hits [ 1 ].column == 22 && hits [ 2 ].line == 4 && hits [ 2 ].column == 40 && hits [ 3 ].line == 6, "each with its line and column" );
	report.expect ( hits.count ( ) == 4 && hits [ 3 ].text == "speed */ int x = speed;" && hits [ 0 ].file == "a.cpp", "and the line's text without its indent" );

	stock::text word;

	report.expect ( workshop::referencing_word_at ( lines, workshop::text_spot { 3, 9 }, word ) && word == "top_speed", "the name under the caret is the whole word" );
	report.expect ( workshop::referencing_word_at ( lines, workshop::text_spot { 3, 6 }, word ) && word == "top_speed", "wherever in it the caret sits" );
	report.expect ( !workshop::referencing_word_at ( lines, workshop::text_spot { 3, 16 }, word ) && !workshop::referencing_word_at ( lines, workshop::text_spot { 99, 0 }, word ), "and there is none on a symbol or past the end" );
	report.expect ( workshop::referencing_name ( stock::text ( "_x9" ) ) && !workshop::referencing_name ( stock::text ( "9x" ) ) && !workshop::referencing_name ( stock::text ( "a-b" ) ) && !workshop::referencing_name ( stock::text ( ) ), "names are letters, digits and _, not starting with a digit" );
	report.expect ( workshop::referencing_code_file ( stock::text ( "x/rules.CPP" ) ) && workshop::referencing_code_file ( stock::text ( "parts.h" ) ) && !workshop::referencing_code_file ( stock::text ( "level.scene" ) ), "C and C++ files are searched" );

}

void tests::versioning_reads_status_and_diffs ( check& report ) {

	workshop::changes_state state;
	stock::text said;
	stock::writer built;

	built.add ( "## main...origin/main [ahead 2, behind 1]" ).letter ( '\0' ).add ( " M rules.cpp" ).letter ( '\0' ).add ( "A  parts/new file.h" ).letter ( '\0' ).add ( "R  module/renamed.cpp" ).letter ( '\0' ).add ( "module/old.cpp" ).letter ( '\0' ).add ( "?? notes.txt" ).letter ( '\0' ).add ( "MM both.cpp" ).letter ( '\0' );
	said = stock::text ( built.get ( ), built.size ( ) );

	report.expect ( workshop::versioning_parse_status ( said, state ) && state.files.count ( ) == 5, "a status lists every changed file" );
	report.expect ( state.branch == "main" && state.upstream == "origin/main" && state.ahead == 2 && state.behind == 1 && state.born, "with the branch, its remote and how far apart they are" );
	report.expect ( state.files.count ( ) == 5 && state.files [ 1 ].path == "parts/new file.h" && state.files [ 2 ].path == "module/renamed.cpp" && state.files [ 2 ].from == "module/old.cpp" && state.files [ 3 ].worked == '?', "paths keep their spaces, a rename its old name and a new file its mark" );
	report.expect ( workshop::versioning_count ( state, true ) == 3 && workshop::versioning_count ( state, false ) == 3, "staged and unstaged changes are counted apart, a file changed in both in each" );
	report.expect ( workshop::versioning_mark ( state.files [ 3 ], false ) == 'A' && workshop::versioning_mark ( state.files [ 0 ], false ) == 'M', "a new file shows as added" );

	workshop::versioning_parse_branch ( stock::text ( "## No commits yet on trunk" ), state );
	report.expect ( state.branch == "trunk" && !state.born && state.upstream.empty ( ), "a branch with no commits yet" );
	workshop::versioning_parse_branch ( stock::text ( "## feature" ), state );
	report.expect ( state.branch == "feature" && state.born && state.ahead == 0 && state.upstream.empty ( ), "and one with no remote" );

	stock::list < stock::text > diff;

	workshop::versioning_parse_diff ( stock::text ( "diff --git a/x b/x\nindex 1..2 100644\n--- a/x\n+++ b/x\n@@ -1,2 +1,2 @@\n keep\r\n-gone\n+came\n" ), diff );
	report.expect ( diff.count ( ) == 4 && diff [ 0 ].starts ( "@@" ) && diff [ 1 ] == " keep" && diff [ 2 ] == "-gone" && diff [ 3 ] == "+came", "a diff keeps its hunks and drops the headers" );

}

void tests::versioning_runs_git_in_a_repository ( check& report ) {

	workshop::changes_state state;
	stock::text root;
	stock::list < stock::text > status;
	stock::text said;
	stock::text why;

	if ( !workshop::versioning_find_git ( state.git ) ) {

		report.skip ( "Git is not installed here" );

		return;

	}

	if ( os::folder_temp_make ( "lathe-git", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	state.folder = root;
	state.found = true;
	panes_git ( report, state, "init", "-q" );
	panes_git ( report, state, "config", "user.name", "Lathe Test" );
	panes_git ( report, state, "config", "user.email", "test@example.invalid" );
	panes_git ( report, state, "config", "commit.gpgsign", "false" );
	panes_git ( report, state, "config", "core.autocrlf", "false" );
	build_write ( root, "rules.cpp", "int one ( ) { return 1; }\n" );
	status.push ( stock::text ( "status" ) );
	status.push ( stock::text ( "--porcelain=v1" ) );
	status.push ( stock::text ( "--branch" ) );
	status.push ( stock::text ( "-z" ) );
	status.push ( stock::text ( "--untracked-files=all" ) );
	report.expect ( workshop::versioning_run ( state, status, said, why ) && workshop::versioning_parse_status ( said, state ) && state.files.count ( ) == 1 && state.files [ 0 ].worked == '?' && !state.born, why.get ( ) );
	panes_git ( report, state, "add", "-A" );
	panes_git ( report, state, "commit", "-q", "-m", "first" );
	build_write ( root, "rules.cpp", "int one ( ) { return 2; }\n" );
	workshop::versioning_run ( state, status, said, why );
	workshop::versioning_parse_status ( said, state );
	report.expect ( state.files.count ( ) == 1 && state.files [ 0 ].worked == 'M' && state.born, "a change after it shows as modified" );

	stock::list < stock::text > diff;

	workshop::versioning_words ( diff, "diff", "--", "rules.cpp" );

	workshop::git_end late = workshop::git_end::FINE;

	for ( int32_t i = 0; i < PANES_LATE_TRIES && late != workshop::git_end::LATE; i++ )
		late = workshop::versioning_ask ( state, diff, said, why, 0 );

	report.expect ( late == workshop::git_end::LATE && why.find ( "gave no answer to diff" ) >= 0, "a Git that is too slow is told from one that refuses" );
	workshop::versioning_run ( state, diff, said, why );
	workshop::versioning_parse_diff ( said, state.diff );
	report.expect ( state.diff.count ( ) == 3 && state.diff [ 1 ] == "-int one ( ) { return 1; }" && state.diff [ 2 ] == "+int one ( ) { return 2; }", "with its diff" );
	os::folder_remove_tree ( root );

}

void tests::errors_view_filters_and_opens ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::text root;

	if ( os::folder_temp_make ( "lathe-errors", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	stock::text rules = stock::path_join ( root, "rules.cpp" );

	build_write ( root, "rules.cpp", "int one ( ) {\n\treturn 1\n}\n" );
	shell_bench_start ( bench );
	shell_bench_open ( bench );
	made.errors.problems.add ( code::problem_level::ERROR, rules.get ( ), 2, 9, "expected ';' after return statement" );
	made.errors.problems.add ( code::problem_level::WARNING, rules.get ( ), 1, 5, "unused function one" );
	made.errors.problems.add ( code::problem_level::NOTE, rules.get ( ), 1, 1, "declared here" );
	workshop::shell_show ( made, workshop::dock_view::ERRORS );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::BUTTON, "1 Error" ) && shell_node ( made, gui::node_kind::BUTTON, "1 Warning" ) && shell_node ( made, gui::node_kind::BUTTON, "1 Message" ), "the Error List counts errors, warnings and messages" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "expected ';'" ) && shell_node ( made, gui::node_kind::TEXT, "unused function" ) && shell_node ( made, gui::node_kind::TEXT, "declared here" ), "and lists each" );

	shell_click ( made, gui::node_kind::BUTTON, "1 Warning" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.errors_hidden [ 1 ] && !shell_node ( made, gui::node_kind::TEXT, "unused function" ) && shell_node ( made, gui::node_kind::TEXT, "expected ';'" ), "a level's button hides its rows" );
	shell_click ( made, gui::node_kind::BUTTON, "1 Warning" );

	made.errors.search = stock::text ( "DECLARED" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "declared here" ) && !shell_node ( made, gui::node_kind::TEXT, "expected ';'" ), "searching keeps the matching rows" );

	made.errors.search = stock::text ( "nothing like it" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No problem matches" ) != nullptr, "and says when none match" );

	made.errors.search = stock::text ( );
	shell_frame_at ( made, nullptr, false );

	gui::node row;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "expected ';'" ), "expected ';'", row ) )
		return;

	shell_frame_at ( made, &row, false );
	shell_frame_at ( made, &row, true );
	shell_frame_at ( made, &row, false );
	report.expect ( made.errors.picked == 0 && made.code.docs.empty ( ), "a click picks a row" );

	gui::pointer_state pointer;

	pointer.x = row.x + row.width * 0.5f;
	pointer.y = row.y + row.height * 0.5f;
	pointer.inside = true;
	pointer.down = true;
	pointer.twice = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	pointer.down = false;
	pointer.twice = false;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.code.docs.count ( ) == 1 && made.code.docs [ 0 ].caret.line == 1, "and a double click opens its file at its line" );

	made.errors.problems = code::problems ( );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::BUTTON, "0 Errors" ) && shell_node ( made, gui::node_kind::TEXT, "Open a project" ), "with no problems it says why" );
	os::folder_remove_tree ( root );

}

void tests::log_view_filters_and_reads ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	play::telling_line one;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	workshop::shell_show ( made, workshop::dock_view::LOG );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Nothing yet" ) != nullptr, "an empty log says how to write to it" );

	for ( int32_t i = 0; i < 500; i++ ) {

		one.serial = ++made.play.telling.serial;
		one.tick = i + 1;
		one.level = i == 499 ? lathe::report_level::FAULT : i % 2 == 0 ? lathe::report_level::NOTE : lathe::report_level::DETAIL;
		one.system = stock::text ( i == 499 ? "game::doors" : "game::coins" );
		one.words = stock::writer ( ).add ( i == 499 ? "no key for door " : "coin " ).number ( i ).take ( );
		made.play.telling.lines.push ( one );

	}

	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::BUTTON, "1 Error" ) && shell_node ( made, gui::node_kind::BUTTON, "0 Warnings" ) && shell_node ( made, gui::node_kind::BUTTON, "250 Notes" ) && shell_node ( made, gui::node_kind::BUTTON, "249 Details" ), "the bar counts each level" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "no key for door 499" ) && !shell_node ( made, gui::node_kind::TEXT, "coin 100" ), "the newest lines are in sight, and rows out of sight are not made" );

	shell_click ( made, gui::node_kind::BUTTON, "1 Error" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.logbook.hidden [ 3 ] && !shell_node ( made, gui::node_kind::TEXT, "no key for door 499" ), "a level's button hides its lines" );
	shell_click ( made, gui::node_kind::BUTTON, "1 Error" );
	made.logbook.search = stock::text ( "DOORS" );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "no key for door 499" ) && !shell_node ( made, gui::node_kind::TEXT, "coin 498" ), "searching finds a system's lines too" );
	made.logbook.search = stock::text ( "nothing like it" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "No line matches" ) != nullptr, "and says when none match" );
	made.logbook.search = stock::text ( );

	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::BUTTON, "1 Error" );

	report.expect ( found != nullptr, "the count of errors is back" );

	if ( found ) {

		gui::node target = *found;

		shell_frame_at ( made, &target, false );
		shell_frame_at ( made, &target, true );
		one.serial = ++made.play.telling.serial;
		one.level = lathe::report_level::FAULT;
		one.tick = 501;
		one.words = stock::text ( "no key for door 500" );
		made.play.telling.lines.push ( one );
		shell_frame_at ( made, &target, true );
		shell_frame_at ( made, &target, false );
		report.expect ( made.logbook.hidden [ 3 ], "a click counts when a line comes in during it" );
		made.logbook.hidden [ 3 ] = false;
		made.play.telling.lines.pop ( );

	}

	stock::writer said;

	report.same ( shell_audit_notes ( made, 1920.0f, 1080.0f, said ), 0, said.get ( ) );
	report.same ( shell_audit_notes ( made, 1100.0f, 700.0f, said ), 0, said.get ( ) );
	report.expect ( shell_node ( made, gui::node_kind::BUTTON, "250" ) && !shell_node ( made, gui::node_kind::TEXT, "System" ), "a narrow view keeps the counts and leaves the system to the tip" );

	const gui::node* line = shell_node ( made, gui::node_kind::TEXT, "no key for door 499" );
	const gui::node* clear = shell_node ( made, gui::node_kind::BUTTON, "Clear the log" );

	report.expect ( line && line->tip == "game::doors: no key for door 499" && line->width >= 200.0f, "the newest line stays in sight when the view shrinks, with room for its message" );
	report.expect ( clear && clear->x + clear->width <= clear->clip_right, "and every button in sight" );

	workshop::action_result read = workshop::actions_command ( *made.registry, *made.at, "play_log level=note last=2" );

	report.expect ( read.fine && read.message == "tick 499, game::coins, note: coin 498\ntick 500, game::doors, error: no key for door 499", read.message.get ( ) );
	report.expect ( !workshop::actions_command ( *made.registry, *made.at, "play_log side=\"player 9\"" ).fine, "and refuses a player who is not there" );
	workshop::shell_act ( made, "play_log_clear" );
	report.expect ( made.play.telling.lines.empty ( ), "clearing empties it" );

	one.serial = ++made.play.telling.serial;
	one.words = stock::text ( "C:/game/module/rules.cpp(8,17): an index outside its array" );
	made.play.telling.lines.push ( one );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	gui::node row;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "rules.cpp(8,17): an index outside its array" ), "a place without its folder", row ) )
		return;

	gui::pointer_state pointer;

	report.expect ( row.tip == one.words, "the tip keeps the whole path" );
	pointer.x = row.x + 20.0f;
	pointer.y = row.y + row.height * 0.5f;
	pointer.inside = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	pointer.down = true;
	pointer.twice = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	report.expect ( made.log.back ( ).starts ( "code_edit" ) && made.log.back ( ).find ( "rules.cpp" ) > 0 && made.log.back ( ).find ( "line=8" ) > 0, made.log.back ( ).get ( ) );

}

void tests::log_view_pauses_on_errors ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	play::telling_line one;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	workshop::shell_show ( made, workshop::dock_view::LOG );
	shell_frame_at ( made, nullptr, false );

	int64_t before = made.play.telling.wrong;

	one.tick = 12;
	one.level = lathe::report_level::FAULT;
	one.words = stock::text ( "C:/game/module/rules.cpp(8): 3 is too many" );
	made.play.telling.waiting.push ( one );
	play::telling_settle ( made.play.telling );
	report.expect ( made.play.telling.wrong > before && !workshop::shell_pauses ( made, before ) && !made.play.paused, "a game goes on after an error at first" );
	shell_click ( made, gui::node_kind::SELECTABLE, "Pause on errors" );
	report.expect ( made.logbook.pausing && made.log.back ( ).starts ( "play_log_pause on=on" ), "the bar's button switches it over" );
	report.expect ( !workshop::shell_pauses ( made, made.play.telling.wrong ), "an error from before does not pause it" );
	report.expect ( workshop::shell_pauses ( made, before ) && made.play.paused && made.logbook.picked == made.play.telling.wrong, "a new one does, and its line is picked" );
	report.expect ( made.status == "paused at tick 12: C:/game/module/rules.cpp(8): 3 is too many", made.status.get ( ) );

	workshop::action_result begun = workshop::actions_command ( *made.registry, *made.at, "play_start paused=true" );

	one.tick = made.play.ticks + 1;
	made.play.telling.waiting.push ( one );

	workshop::action_result stepped = workshop::actions_command ( *made.registry, *made.at, "play_step ticks=20" );

	report.expect ( begun.fine && stepped.fine && stepped.message.starts ( "paused at tick " ) && made.play.ticks == one.tick, stepped.message.get ( ) );
	workshop::actions_command ( *made.registry, *made.at, "play_stop" );
	shell_click ( made, gui::node_kind::SELECTABLE, "Pause on errors" );
	report.expect ( !made.logbook.pausing, "and a second click switches it back" );

}

void tests::output_view_writes_builds_and_opens_lines ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	code::problems found;
	stock::text file;
	int32_t number = 0;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	found.add ( code::problem_level::ERROR, "C:/game/module/rules.cpp", 12, 4, "expected ';'" );
	found.add ( code::problem_level::WARNING, "C:/game/module/parts.h", 3, 1, "unused" );
	workshop::views_output_build ( made, stock::text ( "Kite" ), false, found, 1250000000ll );
	report.expect ( made.output_build.count ( ) == 4 && made.output_build [ 0 ].starts ( "Build started at " ) && made.output_build [ 0 ].ends ( ": Kite" ), "a build writes when it started" );
	report.expect ( made.output_build.count ( ) == 4 && made.output_build [ 1 ] == "C:/game/module/rules.cpp(12,4): error: expected ';'", "each problem as file(line,column): level: message" );
	report.expect ( made.output_build.count ( ) == 4 && made.output_build [ 3 ] == "========== Build failed in 1.25 s: 1 error, 1 warning ==========", "and how it ended" );
	report.expect ( workshop::views_output_place ( made.output_build [ 1 ], file, number ) && file == "C:/game/module/rules.cpp" && number == 12, "a problem's line names its file and line" );
	report.expect ( !workshop::views_output_place ( made.output_build [ 0 ], file, number ) && !workshop::views_output_place ( stock::text ( "odd (x): y" ), file, number ), "other lines do not" );

	workshop::shell_show ( made, workshop::dock_view::OUTPUT );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Build failed in 1.25 s" ) && shell_node ( made, gui::node_kind::CHOICE, "Build" ), "the Output view shows the build output" );

	made.output_source = OUTPUT_SOURCE_LATHE;
	workshop::shell_say ( made, "something happened" );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "something happened" ) && !shell_node ( made, gui::node_kind::TEXT, "Build failed" ), "or what the editor said" );

	made.output_source = OUTPUT_SOURCE_BUILD;
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Clear all" );
	report.expect ( made.output_build.empty ( ), "Clear all empties it" );

	for ( int32_t i = 0; i < SHELL_OUTPUT_MOST + 10; i++ )
		workshop::views_output_add ( made, stock::text ( "x" ) );

	report.expect ( made.output_build.count ( ) == SHELL_OUTPUT_MOST, "and it keeps the newest lines" );

}

void tests::references_action_and_view_find_uses ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;
	stock::text root;
	stock::text why;

	if ( os::folder_temp_make ( "lathe-references", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	os::folder_create ( stock::path_join ( root, "project" ) );
	os::folder_create ( stock::path_join ( root, "module" ) );
	os::folder_create ( stock::path_join ( root, "module/parts" ) );
	build_write ( stock::path_join ( root, "module/parts" ), "parts.h", "struct player {\n\tfloat speed = 5.0f;\n};" );
	build_write ( stock::path_join ( root, "module" ), "rules.cpp", "void move ( player& who ) {\n\twho.x += who.speed; // speed\n}" );
	build_write ( stock::path_join ( root, "module" ), "notes.txt", "speed speed" );

	workshop::project game;

	game.file = stock::path_join ( root, "project/game.lathe" );
	game.folder = stock::path_join ( root, "project" );
	game.name = stock::text ( "Game" );
	game.module = stock::text ( "../module" );
	shell_bench_start ( bench );
	at.game = &game;
	shell_bench_open ( bench );

	workshop::action_result bare = workshop::actions_command ( registry, at, "code_references name=speed" );

	report.expect ( bare.fine && made.references.hits.count ( ) == 2 && made.references.name == "speed" && bare.message == "2 references to speed in 2 files", bare.message.get ( ) );
	report.expect ( bare.value.find ( "parts.h(2,8): float speed = 5.0f;" ) >= 0 && bare.value.find ( "rules.cpp(2,15)" ) >= 0, "each use is listed with its place and line" );
	report.expect ( workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::REFERENCES ) ), "and the References view shows them" );

	workshop::text_document open;

	workshop::writing_load ( open, stock::path_join ( root, "module/rules.cpp" ), why );
	open.lines [ 0 ] = stock::text ( "void move ( player& who ) { float speed = who.speed;" );
	made.code.docs.push ( open );
	workshop::actions_command ( registry, at, "code_references name=speed" );
	report.expect ( made.references.hits.count ( ) == 4, "a file open with changes is searched as it is in the editor" );
	report.expect ( !workshop::actions_command ( registry, at, "code_references name=\"a b\"" ).fine, "only a name can be searched" );

	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "4 references in 2 files" ) && shell_node ( made, gui::node_kind::TEXT, "parts.h" ) && shell_node ( made, gui::node_kind::TEXT, "module" ) && shell_node ( made, gui::node_kind::TEXT, "     2" ), "the view groups them by file, with the folder and each line's number" );

	int32_t marked = 0;

	for ( const gui::node& one : made.ui.nodes )
		marked += one.kind == gui::node_kind::TEXT && one.inked && one.words == "speed" && one.fill == gui::tone::ACCENT_SOFT ? 1 : 0;

	report.expect ( marked >= 4, "and the name found is marked in every line" );

	made.code.docs.clear ( );

	gui::node row;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "float" ), "the line in parts.h", row ) )
		return;

	gui::pointer_state pointer;

	shell_frame_at ( made, &row, false );
	pointer.x = row.x + row.width * 0.5f;
	pointer.y = row.y + row.height * 0.5f;
	pointer.inside = true;
	pointer.down = true;
	pointer.twice = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	pointer.down = false;
	pointer.twice = false;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.code.docs.count ( ) == 1 && made.code.docs [ 0 ].name == "parts.h" && made.code.docs [ 0 ].caret.line == 1, "a double click opens the use" );

	made.code.docs [ 0 ].caret = workshop::text_spot { 1, 9 };
	made.code.docs [ 0 ].anchor = made.code.docs [ 0 ].caret;
	made.code.active = 0;
	made.ui.focus = made.code.editor;
	made.ui.keys.chords.push ( stock::text ( "Shift+F12" ) );
	workshop::shell_show ( made, workshop::dock_view::CODE );
	shell_frame_at ( made, nullptr, false );
	made.ui.focus = made.code.editor;
	made.ui.keys.chords.push ( stock::text ( "Shift+F12" ) );
	shell_frame_at ( made, nullptr, false );
	report.expect ( made.references.name == "speed" && made.log.back ( ).starts ( "code_references name=\"speed\"" ), "Shift+F12 in the code editor finds the name under the caret" );
	at.game = nullptr;
	os::folder_remove_tree ( root );

}

void tests::changes_view_stages_and_commits ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_context& at = bench.at;
	workshop::action_registry& registry = bench.registry;
	workshop::changes_state plain;
	stock::text root;

	if ( !workshop::versioning_find_git ( plain.git ) ) {

		report.skip ( "Git is not installed here" );

		return;

	}

	if ( os::folder_temp_make ( "lathe-changes", root ) != os::file_error::NONE ) {

		report.expect ( false, "a temporary folder is made" );

		return;

	}

	os::folder_create ( stock::path_join ( root, "project" ) );
	os::folder_create ( stock::path_join ( root, "module" ) );
	build_write ( stock::path_join ( root, "module" ), "rules.cpp", "int one ( ) { return 1; }\n" );
	build_write ( root, "readme.txt", "hello\n" );

	workshop::project game;

	game.file = stock::path_join ( root, "project/game.lathe" );
	game.folder = stock::path_join ( root, "project" );
	game.name = stock::text ( "Game" );
	game.module = stock::text ( "../module" );
	shell_bench_start ( bench );
	at.game = &game;
	shell_bench_open ( bench );
	workshop::shell_show ( made, workshop::dock_view::CHANGES );
	shell_frame_at ( made, nullptr, false );
	panes_settle ( made );
	report.expect ( !made.changes.repository && shell_node ( made, gui::node_kind::BUTTON, "Create Git Repository" ), "a game outside Git offers to make a repository" );

	shell_click ( made, gui::node_kind::BUTTON, "Create Git Repository" );
	panes_settle ( made );
	plain.folder = workshop::browsing_root ( game );
	plain.found = true;
	panes_git ( report, plain, "config", "user.name", "Lathe Test" );
	panes_git ( report, plain, "config", "user.email", "test@example.invalid" );
	panes_git ( report, plain, "config", "commit.gpgsign", "false" );
	panes_git ( report, plain, "config", "core.autocrlf", "false" );
	workshop::versioning_refresh ( made.changes );
	panes_settle ( made );
	report.expect ( made.changes.repository && made.changes.files.count ( ) == 2 && shell_node ( made, gui::node_kind::TEXT, "Changes (2)" ) && shell_node ( made, gui::node_kind::TEXT, "rules.cpp" ), "then it lists the new files as changes" );

	gui::node row;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "readme.txt" ), "readme.txt", row ) )
		return;

	shell_click ( made, gui::node_kind::TEXT, "readme.txt" );
	panes_settle ( made );
	report.expect ( made.changes.picked == "readme.txt" && made.changes.diff.count ( ) == 2 && made.changes.diff [ 1 ] == "+hello", "a click on a file shows what changed" );

	shell_frame_at ( made, &row, false );
	shell_frame_at ( made, &row, false );
	shell_click ( made, gui::node_kind::BUTTON, "Stage" );
	panes_settle ( made );
	report.expect ( workshop::versioning_count ( made.changes, true ) == 1 && shell_node ( made, gui::node_kind::TEXT, "Staged Changes (1)" ) && shell_node ( made, gui::node_kind::TEXT, "Changes (1)" ), "Stage moves it into the staged changes" );

	made.changes.message = stock::text ( "Add the readme" );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Commit Staged" );
	panes_settle ( made );

	stock::list < stock::text > log;
	stock::text said;
	stock::text why;

	workshop::versioning_words ( log, "log", "-1", "--format=%s" );
	workshop::versioning_run ( plain, log, said, why );
	report.expect ( said.starts ( "Add the readme" ) && made.changes.files.count ( ) == 1 && made.changes.message.empty ( ) && made.changes.born, "Commit Staged commits it with the message, leaving the other change" );

	made.changes.message = stock::text ( "The rest" );
	shell_frame_at ( made, nullptr, false );
	shell_click ( made, gui::node_kind::BUTTON, "Commit All" );
	panes_settle ( made );
	workshop::versioning_run ( plain, log, said, why );
	report.expect ( said.starts ( "The rest" ) && made.changes.files.empty ( ) && shell_node ( made, gui::node_kind::TEXT, "No changes" ), stock::writer ( ).add ( "and Commit All commits everything, but Git said: " ).add ( made.changes.problem ).add ( why ).take ( ).get ( ) );

	workshop::action_result listed = workshop::actions_command ( registry, at, "git_status" );

	report.expect ( listed.fine && listed.value.starts ( "## " ), listed.message.get ( ) );
	workshop::actions_command ( registry, at, "git_push" );
	panes_settle ( made );
	report.expect ( !made.changes.problem.empty ( ), "pushing with no remote is refused by Git, and the view says why" );

	workshop::changes_state* shown = at.changes;

	at.changes = nullptr;
	listed = workshop::action_result ( );

	for ( int32_t i = 0; i < PANES_LATE_TRIES && listed.message.empty ( ); i++ ) {

		workshop::changes_state asked;

		workshop::committing_state ( at, asked, listed, 0 );

	}

	report.expect ( listed.message.find ( "gave no answer" ) >= 0, "a slow Git is not taken for a folder outside any repository" );
	at.changes = shown;
	at.game = nullptr;
	os::folder_remove_tree ( root );

}

bool tests::panes_code_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	workshop::views_code_draw ( given, paint, 0.0f, 0.0f, PANES_CODE_WIDTH, PANES_CODE_HEIGHT );

	return true;

}

void tests::code_view_draws_suggestions_and_hints ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	const char* names [ 7 ] = { "return", "vector2", "speed", "move", "RED", "stock", "other" };
	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::text_document doc;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > listed;
	stock::list < uint8_t > hinted;
	stock::text why;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	doc.path = stock::text ( "rules.cpp" );
	doc.lines.clear ( );
	doc.lines.push ( stock::text ( "void move ( player& who ) {" ) );
	doc.lines.push ( stock::text ( "\twho.x += speed;" ) );
	doc.lines.push ( stock::text ( "}" ) );
	made.code.docs.push ( doc );
	made.code.active = 0;
	made.code.box [ 2 ] = PANES_CODE_WIDTH;
	made.code.box [ 3 ] = PANES_CODE_HEIGHT;

	const float* clear = gui::style_color ( made.look, gui::tone::BACKGROUND );

	report.expect ( graphics::offscreen_draw ( on, PANES_CODE_WIDTH, PANES_CODE_HEIGHT, clear, panes_code_fill, &made, plain, why ), why.get ( ) );

	for ( int32_t i = 0; i < 7; i++ ) {

		workshop::suggestion one;

		one.name = stock::text ( names [ i ] );
		one.kind = static_cast < workshop::suggestion_kind > ( i );
		one.detail = stock::text ( i == 1 ? "enum" : i == 2 ? "a detail that is far too long to fit beside the name in the list" : "" );
		made.code.suggested.push ( one );

	}

	made.code.suggesting = true;
	made.code.pick = 2;
	report.expect ( graphics::offscreen_draw ( on, PANES_CODE_WIDTH, PANES_CODE_HEIGHT, clear, panes_code_fill, &made, listed, why ), why.get ( ) );

	float box [ 4 ] = { };

	workshop::views_code_popup_box ( made, made.code.docs [ 0 ], box );

	int32_t row_pixels [ 7 ] = { };

	for ( int32_t i = 0; i < 7; i++ )
		row_pixels [ i ] = ( static_cast < int32_t > ( box [ 1 ] + made.look.space_small + ( static_cast < float > ( i ) + 0.1f ) * CODE_POPUP_ROW ) * PANES_CODE_WIDTH + static_cast < int32_t > ( box [ 0 ] + box [ 2 ] * 0.5f ) ) * 4;

	bool alike = true;

	for ( int32_t i = 0; i < 7; i++ )
		alike = alike && ( i == 2 || listed [ row_pixels [ i ] + 2 ] == listed [ row_pixels [ 0 ] + 2 ] );

	report.expect ( alike && listed [ row_pixels [ 2 ] + 2 ] != listed [ row_pixels [ 0 ] + 2 ], "the list lies over the code with only the picked row marked" );
	report.expect ( listed [ row_pixels [ 0 ] ] != plain [ row_pixels [ 0 ] ], "and it covers what is under it" );

	code::problem wrong;

	wrong.file = stock::text ( "rules.cpp" );
	wrong.line = 2;
	wrong.column = 11;
	wrong.level = code::problem_level::ERROR;
	wrong.message = stock::text ( "speed is not declared" );
	made.errors.problems.items.push ( wrong );
	made.code.suggesting = false;
	made.code.hovered_problem = 0;
	made.ui.pointer.x = 200.0f;
	made.ui.pointer.y = 200.0f;
	report.expect ( graphics::offscreen_draw ( on, PANES_CODE_WIDTH, PANES_CODE_HEIGHT, clear, panes_code_fill, &made, hinted, why ), why.get ( ) );

	int32_t inside = ( 224 * PANES_CODE_WIDTH + 204 ) * 4;

	report.expect ( hinted [ inside ] != plain [ inside ], "resting on a problem shows what it says under the pointer" );
	made.errors.problems.items.clear ( );
	made.code.docs.clear ( );
	gpu::device_close ( on );

}
void tests::order_view_says_why_systems_wait ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	workshop::journal_create ( bench.doc );
	shell_bench_open ( bench );
	workshop::shell_show ( made, workshop::dock_view::ORDER );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.order.known.built && made.order.rows [ static_cast < int32_t > ( world::phase::TICK ) ].count ( ) > 2, "before play the view already orders the engine's systems" );

	const world::order_row* waits = nullptr;

	for ( const world::order_row& one : made.order.rows [ static_cast < int32_t > ( world::phase::TICK ) ] )
		if ( !waits && !one.waits.empty ( ) )
			waits = &one;

	if ( !report.expect ( waits, "one of them waits for another" ) )
		return;

	stock::text name = made.order.known.systems [ waits->system ].name;
	stock::text why = workshop::views_order_reason ( made.order, waits->waits [ 0 ] );

	made.order.search = name;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, name.get ( ) ) && !shell_node ( made, gui::node_kind::TEXT, why.get ( ) ), "a search leaves its row, closed" );

	const gui::node* found = shell_node ( made, gui::node_kind::TEXT, name.get ( ) );

	if ( !found )
		return;

	float x = found->x + found->width * 0.5f;
	float y = found->y + found->height * 0.5f;

	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x, y, false );
	report.expect ( made.order.picked == name && shell_node ( made, gui::node_kind::TEXT, why.get ( ) ), why.get ( ) );

	int32_t tick = static_cast < int32_t > ( world::phase::TICK );
	int32_t last = made.order.rows [ tick ].count ( ) - 1;
	int32_t commas = 0;

	for ( int32_t i = 0; i < made.order.after [ tick ] [ last ].size ( ); i++ )
		commas += made.order.after [ tick ] [ last ] [ i ] == ',' ? 1 : 0;

	report.expect ( made.order.after [ tick ].count ( ) == last + 1 && commas + 1 < made.order.rows [ tick ] [ last ].waits.count ( ), "a row names only what it waits for directly" );

	int32_t engine = 0;
	int32_t game = 0;

	for ( const gui::node& one : made.ui.nodes ) {

		engine += one.shape == gui::glyph::SETTINGS && one.ink == gui::tone::TEXT_DIM ? 1 : 0;
		game += one.shape == gui::glyph::CODE && one.ink == gui::tone::ACCENT ? 1 : 0;

	}

	report.expect ( made.order.known.systems [ waits->system ].module < 0 && engine > 0 && !game, "a system of the engine is not marked as the game's" );
	made.order.search = stock::text ( );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node header;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::TEXT, "Tick" ), "Tick", header ) )
		return;

	x = header.x + header.width * 0.5f;
	y = header.y + header.height * 0.5f;
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );
	report.expect ( !shell_node ( made, gui::node_kind::TEXT, name.get ( ) ) && shell_node ( made, gui::node_kind::TEXT, "Tick" ), "a click on a phase folds its systems away" );

}

void tests::panes_tests ( suite& into ) {

	into.add ( "order_view_says_why_systems_wait", order_view_says_why_systems_wait );
	into.add ( "referencing_finds_names_outside_comments_and_text", referencing_finds_names_outside_comments_and_text );
	into.add ( "versioning_reads_status_and_diffs", versioning_reads_status_and_diffs );
	into.add ( "versioning_runs_git_in_a_repository", versioning_runs_git_in_a_repository );
	into.add ( "errors_view_filters_and_opens", errors_view_filters_and_opens );
	into.add ( "log_view_filters_and_reads", log_view_filters_and_reads );
	into.add ( "log_view_pauses_on_errors", log_view_pauses_on_errors );
	into.add ( "output_view_writes_builds_and_opens_lines", output_view_writes_builds_and_opens_lines );
	into.add ( "references_action_and_view_find_uses", references_action_and_view_find_uses );
	into.add ( "code_view_draws_suggestions_and_hints", code_view_draws_suggestions_and_hints );
	into.add ( "changes_view_stages_and_commits", changes_view_stages_and_commits );

}