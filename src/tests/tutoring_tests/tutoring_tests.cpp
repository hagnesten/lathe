#include "tests/tutoring_tests/tutoring_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/shell/shell.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::tutoring_reads_steps ( check& report ) {

	workshop::tutorial read;
	const char* text = workshop::tutoring_built_in ( );

	report.expect ( workshop::tutoring_parse ( text, stock::length ( text ), "first_scene", read ) && read.title == "Your first scene" && read.steps.count ( ) == 5 && read.steps [ 0 ].view == "hierarchy" && read.steps [ 0 ].waits == "entity_create" && read.steps [ 4 ].waits == "play_start", "the built-in tutorial has five steps, each with its view and the action it waits for" );
	report.expect ( !workshop::tutoring_parse ( "lathe tutorial 1\nstep nowhere entity_create\nGo.\n", 47, "x", read ), "a step in a view that does not exist is refused" );
	report.expect ( !workshop::tutoring_parse ( "lathe tutorial 1\nstep scene\nGo.\n", 32, "x", read ) && !workshop::tutoring_parse ( "lathe scene 1\n", 14, "x", read ), "so are a step that waits for nothing and another kind of file" );

	const char* two = "lathe tutorial 1\ntitle Lights\nstep inspector field_set\nTurn the light up:\nset its intensity.\n";

	report.expect ( workshop::tutoring_parse ( two, stock::length ( two ), "lights", read ) && read.steps.count ( ) == 1 && read.steps [ 0 ].words == "Turn the light up: set its intensity.", "a step's lines join into its words" );

}

void tests::tutoring_follows_actions ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::project game;
	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "tutoring", root ) == os::file_error::NONE, "a project folder is made" ) )
		return;

	game.folder = root;
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	report.expect ( workshop::actions_command ( registry, at, "tutorial_start" ).fine && made.tutoring.active && made.tutoring.at == 0, "tutorial_start starts the built-in tutorial" );

	workshop::action_result created = workshop::actions_command ( registry, at, "entity_create" );

	report.expect ( created.fine && made.tutoring.at == 1, "running the action a step waits for goes on to the next" );
	report.expect ( workshop::actions_command ( registry, at, "edit_undo" ).fine && made.tutoring.at == 1, "other actions do not" );
	report.expect ( workshop::actions_command ( registry, at, "tutorial_skip" ).fine && made.tutoring.at == 2, "tutorial_skip goes on without waiting" );
	report.expect ( workshop::actions_command ( registry, at, "tutorial_skip" ).fine && workshop::actions_command ( registry, at, "tutorial_skip" ).fine && workshop::actions_command ( registry, at, "tutorial_skip" ).fine && !made.tutoring.active && made.tutoring.finished, "after the last step the tutorial is finished" );
	report.expect ( !workshop::actions_command ( registry, at, "tutorial_stop" ).fine, "stopping with none running is refused" );

	stock::text folder = stock::path_join ( root, TUTORING_FOLDER );
	const char* mine = "lathe tutorial 1\ntitle Lights\nstep inspector field_set\nTurn the light up.\n";

	os::folder_create ( folder );
	os::file_replace ( stock::path_join ( folder, stock::text ( "lights.tutorial" ) ), mine, stock::length ( mine ) );

	workshop::action_result listed = workshop::actions_command ( registry, at, "tutorial_list" );

	report.expect ( listed.fine && listed.value == "first_scene: Your first scene\nlights: Lights", "the project's own tutorials are listed after the built-in one" );
	report.expect ( workshop::actions_command ( registry, at, "tutorial_start name=lights" ).fine && made.tutoring.running.title == "Lights" && !workshop::actions_command ( registry, at, "tutorial_start name=nothing" ).fine, "they start by name, and a missing one is refused" );
	report.expect ( workshop::actions_command ( registry, at, "tutorial_stop" ).fine && !made.tutoring.active, "tutorial_stop ends it" );
	os::folder_remove_tree ( root );

}

void tests::tutoring_view_shows_the_step_and_marks_its_view ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	workshop::shell_act ( made, "view_show view=tutorial" );
	workshop::shell_act ( made, "tutorial_start" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	bool counted = false;
	bool marked = false;

	for ( const gui::node& node : made.ui.nodes ) {

		counted = counted || node.words == "Your first scene, step 1 of 5";
		marked = marked || ( node.words == "Hierarchy" && node.ink == gui::tone::ACCENT );

	}

	report.expect ( counted, "the Tutorial view shows the step and how many there are" );
	report.expect ( marked, "and the tab of the view the step points at is marked" );

}

void tests::tutoring_tests ( suite& into ) {

	into.add ( "tutoring_reads_steps", tutoring_reads_steps );
	into.add ( "tutoring_follows_actions", tutoring_follows_actions );
	into.add ( "tutoring_view_shows_the_step_and_marks_its_view", tutoring_view_shows_the_step_and_marks_its_view );

}