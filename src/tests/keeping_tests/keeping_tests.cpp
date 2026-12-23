#include "tests/keeping_tests/keeping_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/keeping/keeping.h"
#include "workshop/shell/shell.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::keeping_keeps_components_from_play ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	workshop::action_registry& registry = bench.registry;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "1 2 3" );
	workshop::journal_set ( bench.doc, one, "shape_2d.color", "1 0 0 1" );
	shell_bench_open ( bench );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	stock::text keep_place ( stock::writer ( ).add ( "play_keep id=@" ).natural ( one ).add ( " type=position" ).get ( ) );
	stock::text keep_shape ( stock::writer ( ).add ( "play_keep id=@" ).natural ( one ).add ( " type=shape_2d" ).get ( ) );

	report.expect ( !workshop::actions_command ( registry, *made.at, keep_place.get ( ) ).fine && !shell_node ( made, gui::node_kind::BUTTON, "Keep after play" ), "keeping needs the game playing, and the pins show only then" );

	shell_click ( made, gui::node_kind::BUTTON, "Play" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	if ( !report.expect ( made.play.playing && made.play.in && shell_node ( made, gui::node_kind::BUTTON, "Keep after play" ), "while playing each component's header has a keep pin" ) )
		return;

	world::world& played = *made.play.in;
	world::entity there = world::scenes_find ( played, one );
	double where [ 3 ] = { 7.0, 8.0, 9.0 };
	float green [ 4 ] = { 0.0f, 1.0f, 0.0f, 1.0f };

	stock::bytes_copy ( world::world_write ( played, there, played.types.position ), where, 24 );
	stock::bytes_copy ( world::world_write ( played, there, played.types.shape_2d ) + 4, green, 16 );

	int32_t steps = bench.doc.steps.count ( );

	workshop::shell_act ( made, keep_place.get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.kept.count ( ) == 1 && made.status.starts ( "keeping position of " ) && shell_node ( made, gui::node_kind::BUTTON, "Kept after play" ), made.status.get ( ) );

	workshop::shell_act ( made, keep_shape.get ( ) );
	workshop::shell_act ( made, keep_shape.get ( ) );
	report.expect ( made.kept.count ( ) == 1 && made.status.starts ( "no longer keeping shape_2d" ), "running it again stops keeping a component" );

	stock::text missing ( stock::writer ( ).add ( "play_keep id=@" ).natural ( one ).add ( " type=sprite_2d" ).get ( ) );
	workshop::action_result refused = workshop::actions_command ( registry, *made.at, missing.get ( ) );

	report.expect ( !refused.fine && refused.message == "that entity has no sprite_2d to keep", refused.message.get ( ) );

	shell_click ( made, gui::node_kind::BUTTON, "Stop" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	stock::text after = journal_text ( bench );

	report.expect ( !made.play.playing && made.kept.empty ( ) && after.find ( "position.value 7.0 8.0 9.0" ) >= 0 && after.find ( "shape_2d.color 1.0 0.0 0.0 1.0" ) >= 0, after.get ( ) );
	report.expect ( bench.doc.steps.count ( ) == steps + 1 && bench.doc.steps.back ( ).title == "Keep play changes" && made.status.starts ( "stopped; kept 1 component" ), made.status.get ( ) );

	workshop::shell_act ( made, "edit_undo" );
	report.expect ( journal_text ( bench ).find ( "position.value 1.0 2.0 3.0" ) >= 0, "undo takes the kept values back" );

	shell_click ( made, gui::node_kind::BUTTON, "Play" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	stock::bytes_copy ( world::world_write ( *made.play.in, world::scenes_find ( *made.play.in, one ), made.play.in->types.position ), where, 24 );
	shell_click ( made, gui::node_kind::BUTTON, "Stop" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( journal_text ( bench ).find ( "position.value 1.0 2.0 3.0" ) >= 0 && made.status == "stopped; the scene is as it was", "with nothing kept, stopping leaves the scene as it was" );

}

void tests::keeping_inspector_edits_the_running_game ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "11 22 33" );
	shell_bench_open ( bench );
	made.selected = one;
	made.at->selection.push ( one );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Play" );
	shell_click ( made, gui::node_kind::BUTTON, "Pause" );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	stock::text before = journal_text ( bench );
	int32_t steps = bench.doc.steps.count ( );
	const gui::node* found = shell_field ( made, "11.0" );

	if ( !report.expect ( made.play.paused && made.play.in && found, "while the game plays the inspector's numbers are fields" ) )
		return;

	float x = found->x + found->width * 0.5f;
	float y = found->y + found->height * 0.5f;

	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x + 10.0f, y, true );
	shell_frame_point ( made, x + 30.0f, y, true );

	double dragged = shell_x ( *made.play.in, one );

	shell_frame_point ( made, x + 30.0f, y, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( dragged > 11.0 && shell_x ( *made.play.in, one ) == dragged && !made.scrubbing, "dragging a number moves the entity in the running game" );
	report.expect ( made.play.past.changes.count ( ) == 1, "a whole drag in one tick is one change" );

	found = shell_field ( made, "22.0" );

	if ( !report.expect ( found, "the other numbers stay fields" ) )
		return;

	x = found->x + found->width * 0.5f;
	y = found->y + found->height * 0.5f;
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x, y, false );

	for ( int32_t i = 0; i < 4; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_point ( made, x, y, false );

	}

	made.ui.keys.typed = stock::text ( "44" );
	shell_frame_point ( made, x, y, false );
	made.ui.keys.enter = true;
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_y ( *made.play.in, one ) == 44.0, made.status.get ( ) );
	report.expect ( journal_text ( bench ) == before.get ( ) && bench.doc.steps.count ( ) == steps, "while the scene and its steps stay as they were" );
	shell_click ( made, gui::node_kind::BUTTON, "Stop" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_field ( made, "22.0" ) && journal_text ( bench ) == before.get ( ), "and stopping shows the scene's own values again" );

}

void tests::keeping_tests ( suite& into ) {

	into.add ( "keeping_keeps_components_from_play", keeping_keeps_components_from_play );
	into.add ( "keeping_inspector_edits_the_running_game", keeping_inspector_edits_the_running_game );

}