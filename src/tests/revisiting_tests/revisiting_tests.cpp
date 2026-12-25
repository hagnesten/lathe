#include "tests/revisiting_tests/revisiting_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/panes_tests/panes_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/journal/journal.h"
#include "workshop/revisiting/revisiting.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::revisiting_repository ( check& report, workshop::changes_state& git, stock::text& root ) {

	if ( !workshop::versioning_find_git ( git.git ) ) {

		report.skip ( "Git is not installed here" );

		return false;

	}

	if ( !report.expect ( os::folder_temp_make ( "lathe-versions", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	git.folder = root;
	git.found = true;
	panes_git ( report, git, "init", "-q" );
	panes_git ( report, git, "config", "user.name", "Lathe Test" );
	panes_git ( report, git, "config", "user.email", "test@example.invalid" );
	panes_git ( report, git, "config", "commit.gpgsign", "false" );
	panes_git ( report, git, "config", "core.autocrlf", "false" );

	return true;

}

void tests::revisiting_keep ( check& report, workshop::changes_state& git, const char* message ) {

	panes_git ( report, git, "add", "-A" );
	panes_git ( report, git, "commit", "-q", "-m", message );

}

void tests::revisiting_reads_a_list_of_commits ( check& report ) {

	stock::list < workshop::scene_version > found;
	stock::text why;

	workshop::revisiting_parse ( stock::text ( "1a2b3c4\t2026-12-01\tMove the\tdoor\nbroken\n5d6e7f8\t2026-11-30\t\n" ), found );

	if ( report.same ( found.count ( ), 2, "a line without its parts is passed over" ) ) {

		report.expect ( found [ 0 ].commit == "1a2b3c4" && found [ 0 ].day == "2026-12-01" && found [ 0 ].message == "Move the\tdoor", "a commit has its name, day and whole message" );
		report.expect ( found [ 1 ].commit == "5d6e7f8" && found [ 1 ].message.empty ( ), "a message may be empty" );

	}

	report.expect ( workshop::revisiting_version_fine ( stock::text ( "HEAD~2" ), why ) && workshop::revisiting_version_fine ( stock::text ( "work/doors" ), why ), "a commit or a branch names a version" );
	report.expect ( !workshop::revisiting_version_fine ( stock::text ( "--output=x" ), why ) && !workshop::revisiting_version_fine ( stock::text ( "HEAD:other" ), why ) && !workshop::revisiting_version_fine ( stock::text ( ), why ), "an option, a path or nothing does not" );

}

void tests::revisiting_compares_and_restores_a_commit ( check& report ) {

	shell_bench bench;
	workshop::changes_state git;
	workshop::project game;
	stock::text root;

	if ( !revisiting_repository ( report, git, root ) )
		return;

	shell_bench_start ( bench );
	game.folder = root;
	game.file = stock::path_join ( root, "game.lathe" );
	bench.at.game = &game;
	bench.doc.name = stock::path_join ( root, "level.scene" );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "4" );
	shell_bench_open ( bench );
	build_write ( root, "level.scene", workshop::shelving_scene_text ( bench.doc ).get ( ) );
	revisiting_keep ( report, git, "first" );
	workshop::journal_set ( bench.doc, one, "health.amount", "9" );

	uint64_t two = workshop::journal_create ( bench.doc );
	workshop::action_result compared = workshop::actions_command ( bench.registry, bench.at, "scene_compare" );
	stock::text changed = stock::writer ( ).add ( "Changed @" ).natural ( one ).add ( " health" ).take ( );
	stock::text added = stock::writer ( ).add ( "Added @" ).natural ( two ).add ( " entity" ).take ( );

	report.expect ( compared.fine && compared.value.find ( changed.get ( ) ) >= 0 && compared.value.find ( added.get ( ) ) >= 0, compared.fine ? compared.value.get ( ) : compared.message.get ( ) );
	report.same ( bench.made.shelving.differences.count ( ), 2, "both changes are kept for the view" );

	workshop::action_result missing = workshop::actions_command ( bench.registry, bench.at, "scene_compare version=nowhere" );

	report.expect ( !missing.fine && missing.message == "there is no level.scene in nowhere", missing.message.get ( ) );

	workshop::action_result back = workshop::actions_command ( bench.registry, bench.at, "scene_restore" );

	report.expect ( back.fine && !workshop::journal_entity ( bench.doc, two ).valid ( ) && journal_text ( bench ).find ( "health.amount 4" ) >= 0, back.message.get ( ) );
	report.expect ( workshop::journal_undo ( bench.doc ) && workshop::journal_entity ( bench.doc, two ).valid ( ) && journal_text ( bench ).find ( "health.amount 9" ) >= 0, "one undo takes the restore back" );
	os::folder_remove_tree ( root );

}

void tests::revisiting_compares_a_pattern_on_disk ( check& report ) {

	shell_bench bench;
	workshop::changes_state git;
	workshop::project game;
	stock::text root;

	if ( !revisiting_repository ( report, git, root ) )
		return;

	shell_bench_start ( bench );
	game.folder = root;
	game.file = stock::path_join ( root, "game.lathe" );
	bench.at.game = &game;
	bench.doc.name = stock::path_join ( root, "level.scene" );
	shell_bench_open ( bench );
	build_write ( root, "patterns/door.pattern", "lathe scene 1\n@3 entity\n@3 name.value \"Door\"\n@3 health.amount 2\n" );
	revisiting_keep ( report, git, "door" );
	build_write ( root, "patterns/door.pattern", "lathe scene 1\n@3 entity\n@3 name.value \"Door\"\n@3 health.amount 7\n" );

	workshop::action_result compared = workshop::actions_command ( bench.registry, bench.at, "scene_compare file=patterns/door.pattern" );

	report.expect ( compared.fine && compared.value == "Changed @3 health Door\n", compared.fine ? compared.value.get ( ) : compared.message.get ( ) );

	if ( report.same ( bench.made.shelving.differences.count ( ), 1, "only the changed component is listed" ) )
		report.expect ( bench.made.shelving.differences [ 0 ].before.find ( "amount 2" ) >= 0 && bench.made.shelving.differences [ 0 ].after.find ( "amount 7" ) >= 0, "with its line then and now" );

	build_write ( root, "patterns/door.pattern", "lathe scene 1\n@3 entity\n@3 name.value \"Door\"\n@3 health.amount 2.0\n@3 position_2d.value 1.0 0.0\n" );
	revisiting_keep ( report, git, "door by hand" );
	build_write ( root, "patterns/door.pattern", "lathe scene 1\n@3 entity\n@3 health.amount 2\n@3 position_2d.value 1 0\n@3 name.value \"Door\"\n" );
	compared = workshop::actions_command ( bench.registry, bench.at, "scene_compare file=patterns/door.pattern" );
	report.expect ( compared.fine && compared.value.empty ( ), compared.fine ? compared.value.get ( ) : compared.message.get ( ) );
	report.expect ( bench.made.shelving.differences.empty ( ), "the same values written another way are not a difference" );

	workshop::action_result outside = workshop::actions_command ( bench.registry, bench.at, "scene_compare file=../elsewhere.pattern" );

	report.expect ( !outside.fine && outside.message.ends ( "is outside the Git repository" ), outside.message.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::revisiting_shows_commits_in_the_states_view ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::changes_state git;
	workshop::project game;
	stock::text root;

	if ( !revisiting_repository ( report, git, root ) )
		return;

	shell_bench_start ( bench );
	game.folder = root;
	game.file = stock::path_join ( root, "game.lathe" );
	bench.at.game = &game;
	bench.doc.name = stock::path_join ( root, "level.scene" );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "health.amount", "4" );
	shell_bench_open ( bench );
	build_write ( root, "level.scene", workshop::shelving_scene_text ( bench.doc ).get ( ) );
	revisiting_keep ( report, git, "Place the first door" );
	workshop::journal_set ( bench.doc, one, "health.amount", "9" );
	workshop::shell_act ( made, "view_show view=states" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "List the commits that changed this scene" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Commits" ) && shell_node ( made, gui::node_kind::TEXT, "Place the first door" ), "the commits of the scene are listed" );
	shell_click ( made, gui::node_kind::BUTTON, "Compare this commit with the scene now" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.shelving.version && made.shelving.differences.count ( ) == 1 && shell_node ( made, gui::node_kind::TEXT, "Changed" ), "a click compares one with the scene" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Health  Amount" ) && shell_node ( made, gui::node_kind::TEXT, "4" ) && shell_node ( made, gui::node_kind::TEXT, "9" ), "with the field's name, its value then and its value now" );
	workshop::journal_set ( bench.doc, one, "health.amount", "4" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.shelving.version && made.shelving.differences.empty ( ), "the list follows the scene" );
	workshop::journal_set ( bench.doc, one, "health.amount", "6" );
	shell_click ( made, gui::node_kind::BUTTON, "Restore the scene to this commit" );
	report.expect ( journal_text ( bench ).find ( "health.amount 4" ) >= 0, "and a click puts it back" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Stop comparing" );
	report.expect ( !made.shelving.version && made.shelving.compared.empty ( ), "Stop comparing ends it" );
	os::folder_remove_tree ( root );

}

void tests::revisiting_tests ( suite& into ) {

	into.add ( "revisiting_reads_a_list_of_commits", revisiting_reads_a_list_of_commits );
	into.add ( "revisiting_compares_and_restores_a_commit", revisiting_compares_and_restores_a_commit );
	into.add ( "revisiting_compares_a_pattern_on_disk", revisiting_compares_a_pattern_on_disk );
	into.add ( "revisiting_shows_commits_in_the_states_view", revisiting_shows_commits_in_the_states_view );

}