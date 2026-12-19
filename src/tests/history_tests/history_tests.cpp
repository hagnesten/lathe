#include "tests/history_tests/history_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/actions/actions.h"
#include "workshop/shell/shell.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/strings/writer/writer.h"

void tests::history_goes_to_any_step ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	workshop::action_result first = workshop::actions_command ( registry, at, "entity_create" );

	workshop::actions_command ( registry, at, "entity_create" );
	workshop::actions_command ( registry, at, stock::text ( stock::writer ( ).add ( "entity_rename id=" ).add ( first.value ).add ( " name=Hero" ).get ( ) ).get ( ) );

	stock::text full = journal_text ( bench );

	report.expect ( bench.doc.steps.count ( ) == 3 && bench.doc.at == 3, "three steps are done" );

	workshop::action_result back = workshop::actions_command ( registry, at, "edit_history step=1" );

	report.expect ( back.fine && bench.doc.at == 1 && bench.doc.steps.count ( ) == 3 && back.message == "went back to step 1", back.message.get ( ) );
	report.expect ( journal_text ( bench ).find ( "Hero" ) < 0, "going back undoes every step after it" );

	workshop::action_result ahead = workshop::actions_command ( registry, at, "edit_history step=3" );

	report.expect ( ahead.fine && bench.doc.at == 3 && journal_text ( bench ) == full, "and going forward redoes them, to the same scene" );
	report.expect ( workshop::actions_command ( registry, at, "edit_history step=0" ).fine && bench.doc.at == 0, "step 0 is the scene as it was opened" );
	report.expect ( !workshop::actions_command ( registry, at, "edit_history step=4" ).fine && !workshop::actions_command ( registry, at, "edit_history step=-1" ).fine && bench.doc.at == 0, "steps outside the history are refused" );

	workshop::actions_command ( registry, at, "edit_history step=2" );

	workshop::action_result listed = workshop::actions_command ( registry, at, "edit_history_list" );

	report.expect ( listed.fine && listed.value.find ( "0   opened" ) >= 0 && listed.value.find ( "saved" ) >= 0 && listed.value.find ( "2 * Create entity" ) >= 0 && listed.value.find ( "3   Rename entity" ) >= 0, listed.value.get ( ) );

	workshop::actions_command ( registry, at, "entity_create" );
	report.expect ( bench.doc.steps.count ( ) == 3 && bench.doc.at == 3 && bench.doc.steps [ 2 ].title == "Create entity", "something new done after going back replaces the steps that were undone" );

	workshop::action_context playing = at;

	playing.playing = true;
	report.expect ( !workshop::actions_command ( registry, playing, "edit_history step=0" ).fine, "and the history cannot be walked while the game plays" );

}

void tests::history_view_lists_and_jumps ( check& report ) {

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
	workshop::shell_act ( made, "entity_create" );
	workshop::shell_act ( made, "entity_create" );
	workshop::shell_show ( made, workshop::dock_view::HISTORY );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Opened " ) && shell_node ( made, gui::node_kind::TEXT, "2 steps" ) && shell_node ( made, gui::node_kind::TEXT, "Create entity" ), "the History view lists the scene as opened and every step" );

	gui::node opened = *shell_node ( made, gui::node_kind::TEXT, "Opened " );

	shell_frame_at ( made, &opened, false );
	shell_frame_at ( made, &opened, true );
	shell_frame_at ( made, &opened, false );
	shell_frame_at ( made, nullptr, false );
	report.expect ( bench.doc.at == 0 && bench.doc.steps.count ( ) == 2 && made.log.back ( ).starts ( "edit_history step=0" ), "a click on a row goes to that step through edit_history" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Create entity" ) != nullptr, "and the undone steps stay listed, so they can be redone" );

	made.play.playing = true;
	shell_frame_at ( made, nullptr, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "stop the game to go back" ) != nullptr, "while the game plays it says why it cannot go back" );
	made.play.playing = false;

}

void tests::history_tests ( suite& into ) {

	into.add ( "history_goes_to_any_step", history_goes_to_any_step );
	into.add ( "history_view_lists_and_jumps", history_view_lists_and_jumps );

}