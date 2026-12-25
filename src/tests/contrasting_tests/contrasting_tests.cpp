#include "tests/contrasting_tests/contrasting_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/panes_tests/panes_tests.h"
#include "tests/revisiting_tests/revisiting_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

stock::text tests::contrasting_said ( check& report, const char* file, const char* before, const char* after ) {

	stock::list < workshop::compared_entity > was;
	stock::list < workshop::compared_entity > now;
	stock::list < workshop::compared_difference > found;
	stock::text name ( file );
	stock::text why;
	stock::writer out;

	if ( !report.expect ( workshop::contrasting_read ( name, before, stock::length ( before ), was, why ) && workshop::contrasting_read ( name, after, stock::length ( after ), now, why ), why.empty ( ) ? "both files are read" : why.get ( ) ) )
		return stock::text ( );

	workshop::comparing_scenes ( was, now, found );

	for ( const workshop::compared_difference& one : found )
		out.letter ( '[' ).add ( workshop::comparing_change_name ( one.change ) ).letter ( ' ' ).add ( one.name ).add ( one.type.empty ( ) ? "" : " / " ).add ( one.type ).letter ( ']' );

	return out.take ( );

}

void tests::contrasting_compares_material_graphs ( check& report ) {

	const char* before = "lathe wires 1\n@1 surface 600.0 0.0\n@1 rough 0.8\n@2 mix 300.0 40.0\n@2 share 0.5\n@3 color 0.0 80.0\n@3 name \"moss\"\n@3 value 0.2 0.4 0.1 1.0\n";
	const char* after = "lathe wires 1\n@1 surface 600.0 0.0\n@1 color from @3\n@1 rough 0.8\n@3 color 0.0 80.0\n@3 name \"moss\"\n@3 value 0.3 0.4 0.1 1.0\n@4 noise 0.0 200.0\n";
	stock::text said = contrasting_said ( report, "graphs/moss.wires", before, after );

	report.expect ( said == "[Added Surface / color][Removed Mix][Changed Color moss / value][Added Noise]", said.get ( ) );
	said = contrasting_said ( report, "graphs/moss.wires", before, before );
	report.expect ( said.empty ( ), said.empty ( ) ? "a graph is the same as itself" : said.get ( ) );

}

void tests::contrasting_compares_state_machines ( check& report ) {

	const char* before =
		"{ \"root\": \"Hips\", \"parameters\": [ { \"name\": \"speed\", \"value\": 0 } ], \"layers\": [ { \"name\": \"Base\", \"start\": \"Idle\","
		"\"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" }, { \"name\": \"Move\", \"clip\": \"Walk\" } ],"
		"\"transitions\": [ { \"from\": \"Idle\", \"to\": \"Move\", \"blend\": 0.25 }, { \"from\": \"Idle\", \"to\": \"Move\", \"blend\": 0.5 } ] } ] }";
	const char* moved =
		"{ \"root\": \"Hips\", \"parameters\": [ { \"name\": \"speed\", \"value\": 0 } ], \"layers\": [ { \"name\": \"Base\", \"start\": \"Idle\","
		"\"states\": [ { \"name\": \"Move\", \"clip\": \"Walk\" }, { \"name\": \"Idle\", \"clip\": \"Idle\" } ],"
		"\"transitions\": [ { \"from\": \"Idle\", \"to\": \"Move\", \"blend\": 0.25 }, { \"from\": \"Idle\", \"to\": \"Move\", \"blend\": 0.5 } ] } ] }";
	const char* faded =
		"{ \"root\": \"Hips\", \"parameters\": [ { \"name\": \"speed\", \"value\": 0 } ], \"layers\": [ { \"name\": \"Base\", \"start\": \"Idle\","
		"\"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" }, { \"name\": \"Move\", \"clip\": \"Walk\" } ],"
		"\"transitions\": [ { \"from\": \"Idle\", \"to\": \"Move\", \"blend\": 0.25 }, { \"from\": \"Idle\", \"to\": \"Move\", \"blend\": 0.75 } ] } ] }";
	const char* jumps =
		"{ \"root\": \"Hips\", \"parameters\": [ { \"name\": \"speed\", \"value\": 0 } ], \"layers\": [ { \"name\": \"Base\", \"start\": \"Idle\","
		"\"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" }, { \"name\": \"Move\", \"clip\": \"Walk\" }, { \"name\": \"Jump\", \"clip\": \"Jump\" } ],"
		"\"transitions\": [ { \"from\": \"Idle\", \"to\": \"Move\", \"blend\": 0.25 }, { \"from\": \"Idle\", \"to\": \"Move\", \"blend\": 0.5 } ] } ] }";
	stock::text said = contrasting_said ( report, "hero.machine", before, moved );

	report.expect ( said.empty ( ), said.empty ( ) ? "states written in another order are the same machine" : said.get ( ) );
	said = contrasting_said ( report, "hero.machine", before, faded );
	report.expect ( said == "[Changed Layer Base: Transition Idle to Move / blend]", said.get ( ) );
	said = contrasting_said ( report, "hero.machine", before, jumps );
	report.expect ( said == "[Added Layer Base: State Jump]", said.get ( ) );

}

void tests::contrasting_refuses_what_it_cannot_read ( check& report ) {

	stock::list < workshop::compared_entity > found;
	stock::text why;

	report.expect ( workshop::contrasting_can ( stock::text ( "a.scene" ) ) && workshop::contrasting_can ( stock::text ( "a.pattern" ) ) && workshop::contrasting_can ( stock::text ( "a.wires" ) ) && workshop::contrasting_can ( stock::text ( "a.machine" ) ), "scenes, patterns, graphs and machines compare" );
	report.expect ( !workshop::contrasting_can ( stock::text ( "a.png" ) ) && !workshop::contrasting_can ( stock::text ( "rules.cpp" ) ), "pictures and code do not" );
	report.expect ( !workshop::contrasting_read ( stock::text ( "a.machine" ), "{ \"layers\": [", 13, found, why ) && why.starts ( "the state machine cannot be read" ), why.get ( ) );
	report.expect ( !workshop::contrasting_read ( stock::text ( "a.machine" ), "[ 1 ]", 5, found, why ) && found.empty ( ), "a list is not a machine" );

}

void tests::contrasting_opens_from_git_changes ( check& report ) {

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
	shell_bench_open ( bench );
	build_write ( root, "moss.wires", "lathe wires 1\n@1 surface 600.0 0.0\n@1 rough 0.8\n" );
	revisiting_keep ( report, git, "moss" );
	build_write ( root, "moss.wires", "lathe wires 1\n@1 surface 600.0 0.0\n@1 rough 0.3\n" );
	workshop::shell_act ( made, "view_show view=changes" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	panes_settle ( made );
	report.expect ( made.changes.repository && shell_node ( made, gui::node_kind::TEXT, "moss.wires" ), "the changed graph is listed" );
	made.changes.picked = stock::text ( "rules.cpp" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !shell_node ( made, gui::node_kind::BUTTON, "Compare parts" ), "code has no parts to compare" );
	made.changes.picked = stock::text ( "moss.wires" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Compare parts" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.shelving.version && made.shelving.differences.count ( ) == 1 && shell_node ( made, gui::node_kind::TEXT, "Surface" ), made.log.empty ( ) ? "the States view shows the graph's nodes" : made.log.back ( ).get ( ) );

	workshop::action_result refused = workshop::actions_command ( bench.registry, bench.at, "scene_compare file=rules.cpp" );

	report.expect ( !refused.fine && refused.message == "only scenes, patterns, material graphs and state machines can be compared", refused.message.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::contrasting_tests ( suite& into ) {

	into.add ( "contrasting_compares_material_graphs", contrasting_compares_material_graphs );
	into.add ( "contrasting_compares_state_machines", contrasting_compares_state_machines );
	into.add ( "contrasting_refuses_what_it_cannot_read", contrasting_refuses_what_it_cannot_read );
	into.add ( "contrasting_opens_from_git_changes", contrasting_opens_from_git_changes );

}