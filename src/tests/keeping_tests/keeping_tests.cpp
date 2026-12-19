#include "tests/keeping_tests/keeping_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/keeping/keeping.h"
#include "workshop/shell/shell.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::keeping_keeps_components_from_play ( check& report ) {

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

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "1 2 3" );
	workshop::journal_set ( bench.doc, one, "shape_2d.color", "1 0 0 1" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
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

void tests::keeping_tests ( suite& into ) {

	into.add ( "keeping_keeps_components_from_play", keeping_keeps_components_from_play );

}