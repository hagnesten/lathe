#include "tests/hollowing_tests/hollowing_tests.h"
#include "tests/carving_tests/carving_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "sim/voxels/chunks/chunks.h"
#include "workshop/handling/handling.h"
#include "workshop/journal/journal.h"
#include "workshop/views/space/space.h"
#include "world/scenes/scenes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

uint64_t tests::hollowing_volume ( shell_bench& bench, const char* rest, gui::node& view ) {

	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	workshop::action_result told = workshop::actions_command ( bench.registry, bench.at, stock::writer ( ).add ( "voxels_add " ).add ( rest ).get ( ) );
	uint64_t id = workshop::actions_id ( told.value.get ( ) );

	shell_bench_open ( bench );
	made.scene.space = true;
	made.selected = id;
	made.chosen.clear ( );
	made.chosen.push ( id );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !found )
		return 0;

	view = *found;
	made.scene.orbit.yaw = 0.0f;
	made.scene.orbit.pitch = 0.0f;
	made.scene.orbit.distance = 8.0f;
	made.scene.orbit.pivot [ 0 ] = 0.0;
	made.scene.orbit.pivot [ 1 ] = 1.5;
	made.scene.orbit.pivot [ 2 ] = 0.0;

	return id;

}

void tests::hollowing_drag ( shell_bench& bench, const gui::node& view, stock::vector3d from, stock::vector3d to, int32_t steps ) {

	workshop::shell& made = bench.made;
	workshop::handle_view seen = workshop::views_space_view ( made.scene.orbit, view.x, view.y, view.width, view.height );
	const double begin [ 3 ] = { from.x, from.y, from.z };
	const double end [ 3 ] = { to.x, to.y, to.z };
	float x = 0.0f;
	float y = 0.0f;
	float to_x = 0.0f;
	float to_y = 0.0f;

	workshop::handling_screen ( seen, begin, x, y );
	workshop::handling_screen ( seen, end, to_x, to_y );
	shell_pointer_held ( made, x, y, false, false );
	shell_pointer_held ( made, x, y, true, false );

	for ( int32_t i = 1; i <= steps; i++ ) {

		float share = static_cast < float > ( i ) / static_cast < float > ( steps );

		shell_pointer_held ( made, stock::lerp ( x, to_x, share ), stock::lerp ( y, to_y, share ), true, false );

	}

	shell_pointer_held ( made, to_x, to_y, false, false );

}

int32_t tests::hollowing_kind_count ( const world::world& game, world::entity one, uint32_t kind ) {

	play::carving_volume what;
	int32_t counts [ CHUNKS_STORED ] = { };

	if ( !play::carving_open ( game, one, what ) )
		return -1;

	sim::chunks_tally ( what.grid, counts );

	return counts [ kind ];

}

void tests::hollowing_brush_cuts_along_a_drag ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	gui::node view;
	uint64_t id = hollowing_volume ( bench, "size=\"4 3 1\" kind=brick", view );
	world::entity one = world::scenes_find ( bench.game, id );
	play::carving_volume what;
	int32_t whole = carving_cells ( bench.game, one );
	int32_t steps = bench.doc.at;
	int32_t open = 0;
	int32_t behind = 0;

	if ( !report.expect ( id != 0, "a volume stands in the 3D scene view" ) )
		return;

	workshop::shell_act ( made, "voxels_brush mode=cut radius=0.3" );
	report.expect ( made.scene.cells.held && made.scene.cells.mode == BRUSHES_CELLS_CUT, made.status.get ( ) );
	hollowing_drag ( bench, view, { -1.5, 1.5, 0.5 }, { 1.5, 1.5, 0.5 }, 1 );
	report.expect ( bench.doc.at == steps + 1 && bench.doc.steps.back ( ).title == "Cut cells", "a drag is one step" );
	report.expect ( play::carving_open ( bench.game, one, what ), "that leaves a volume" );

	for ( int32_t x = 6; x < 34; x++ ) {

		open += sim::chunks_kind ( what.grid, x, 15, 9 ) == 0 && sim::chunks_kind ( what.grid, x, 15, 8 ) == 0;
		behind += sim::chunks_kind ( what.grid, x, 15, 6 ) != 0;

	}

	report.same ( open, 28, "a fast drag leaves no gap in the groove" );
	report.same ( behind, 28, "which is as deep as the brush reaches and no deeper" );

	int32_t left = what.grid.head->solid;

	report.expect ( left < whole && made.status.find ( stock::writer ( ).number ( whole - left ).add ( " cells taken out" ).get ( ) ) >= 0, made.status.get ( ) );
	workshop::shell_act ( made, "edit_undo" );
	report.same ( carving_cells ( bench.game, one ), whole, "undone it is whole" );
	hollowing_drag ( bench, view, { -1.5, 1.5, 0.5 }, { 1.5, 1.5, 0.5 }, 40 );
	left = carving_cells ( bench.game, one );
	workshop::shell_act ( made, "edit_undo" );
	hollowing_drag ( bench, view, { 0.0, 1.5, 0.5 }, { 0.0, 1.5, 0.5 }, 30 );
	report.expect ( whole - carving_cells ( bench.game, one ) < 80 && whole - left > 200, "and holding the brush still does not dig on" );
	play::carving_close ( );

}

void tests::hollowing_brush_fills_and_paints ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	gui::node view;
	uint64_t id = hollowing_volume ( bench, "size=\"4 3 1\" kind=brick", view );
	world::entity one = world::scenes_find ( bench.game, id );
	int32_t whole = carving_cells ( bench.game, one );

	if ( !report.expect ( id != 0, "a volume stands in the 3D scene view" ) )
		return;

	workshop::shell_act ( made, "voxels_brush mode=paint radius=0.3 kind=wood" );
	hollowing_drag ( bench, view, { -1.0, 2.0, 0.5 }, { 1.0, 2.0, 0.5 }, 3 );

	int32_t wood = hollowing_kind_count ( bench.game, one, 3 );

	report.expect ( wood > 100 && bench.doc.steps.back ( ).title == "Paint cells", stock::writer ( ).number ( wood ).add ( " cells are painted" ).get ( ) );
	report.same ( carving_cells ( bench.game, one ), whole, "and none is added or lost" );
	workshop::shell_act ( made, "voxels_brush mode=cut shape=box radius=0.3" );
	hollowing_drag ( bench, view, { 0.0, 1.0, 0.5 }, { 0.0, 1.0, 0.5 }, 1 );

	int32_t left = carving_cells ( bench.game, one );

	report.same ( whole - left, 6 * 6 * 3, "a box takes a square hole half as deep as it is wide" );
	workshop::shell_act ( made, "voxels_brush mode=fill kind=steel" );
	report.expect ( made.scene.cells.shape == lathe::CARVE_BOX && made.scene.cells.radius == 0.3f, "another mode keeps the shape and reach" );
	hollowing_drag ( bench, view, { 0.0, 1.0, 0.2 }, { 0.0, 1.0, 0.2 }, 1 );
	report.expect ( bench.doc.steps.back ( ).title == "Fill cells" && hollowing_kind_count ( bench.game, one, 5 ) >= 6 * 6 * 3, "filling the hole's floor fills it up in the picked kind" );
	report.same ( carving_cells ( bench.game, one ), whole, "to the volume's face and no farther" );
	play::carving_close ( );

}

void tests::hollowing_brush_builds_in_an_empty_volume ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	gui::node view;
	uint64_t id = hollowing_volume ( bench, "size=\"4 3 1\" kind=none", view );
	world::entity one = world::scenes_find ( bench.game, id );
	play::carving_volume what;

	if ( !report.expect ( id != 0, "a volume stands in the 3D scene view" ) )
		return;

	int32_t steps = bench.doc.at;

	workshop::shell_act ( made, "voxels_brush mode=cut radius=0.3" );
	hollowing_drag ( bench, view, { -1.0, 1.5, 0.5 }, { 1.0, 1.5, 0.5 }, 3 );
	report.expect ( bench.doc.at == steps && world::scenes_find ( bench.game, id ).valid ( ) && !made.scene.lifting.id, "cutting where nothing is changes nothing and does not drag the volume along" );
	workshop::shell_act ( made, "voxels_brush mode=fill kind=1" );
	hollowing_drag ( bench, view, { -1.0, 1.5, -0.5 }, { 1.0, 1.5, -0.5 }, 3 );
	report.expect ( bench.doc.at == steps + 1 && play::carving_open ( bench.game, one, what ) && what.grid.head->solid > 100, "filling starts at the far side" );
	report.expect ( sim::chunks_kind ( what.grid, 20, 15, 0 ) == 1 && sim::chunks_kind ( what.grid, 20, 15, 9 ) == 0, "and grows from there" );
	play::carving_close ( );

}

void tests::hollowing_brush_follows_a_turned_volume ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	gui::node view;
	uint64_t id = hollowing_volume ( bench, "size=\"4 3 1\" kind=brick", view );
	world::entity one = world::scenes_find ( bench.game, id );
	int32_t whole = carving_cells ( bench.game, one );

	if ( !report.expect ( id != 0, "a volume stands in the 3D scene view" ) )
		return;

	workshop::journal_set ( bench.doc, id, "rotation.value", "0 0.7071068 0 0.7071068" );
	workshop::journal_set ( bench.doc, id, "position.value", "3 1.5 0" );
	made.scene.orbit.pivot [ 0 ] = 3.0;
	workshop::shell_act ( made, "voxels_brush mode=cut shape=box radius=0.3" );
	hollowing_drag ( bench, view, { 3.0, 1.5, 2.0 }, { 3.0, 1.5, 2.0 }, 1 );
	report.same ( whole - carving_cells ( bench.game, one ), 6 * 6 * 3, "a turned volume is cut where the pointer is, in line with its cells" );
	play::carving_close ( );

}

void tests::hollowing_brush_is_put_down ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	gui::node view;
	uint64_t id = hollowing_volume ( bench, "size=\"4 3 1\" kind=brick", view );
	int32_t steps = bench.doc.at;

	if ( !report.expect ( id != 0, "a volume stands in the 3D scene view" ) )
		return;

	shell_click ( made, gui::node_kind::SELECTABLE, "Cut cells" );
	report.expect ( made.scene.cells.held && made.scene.cells.mode == BRUSHES_CELLS_CUT, "a click on its button takes the brush up" );
	shell_click ( made, gui::node_kind::SELECTABLE, "Paint cells" );
	report.expect ( made.scene.cells.held && made.scene.cells.mode == BRUSHES_CELLS_PAINT, "another button changes what it does" );
	report.expect ( workshop::shell_shortcut ( made, "Escape" ) && !made.scene.cells.held, "Escape puts it down" );
	workshop::shell_act ( made, "voxels_brush mode=fill" );
	workshop::shell_act ( made, "tool_turn" );
	report.expect ( !made.scene.cells.held, "so does a tool" );
	workshop::shell_act ( made, "voxels_brush mode=fill" );
	workshop::shell_act ( made, "tool_measure" );
	report.expect ( !made.scene.cells.held && made.scene.measure.held, "and the measure tool" );
	workshop::shell_act ( made, "voxels_brush mode=fill" );
	report.expect ( made.scene.cells.held && !made.scene.measure.held, "which it puts down in turn" );
	workshop::shell_act ( made, "voxels_brush kind=cheese" );
	report.expect ( made.status.find ( "no kind" ) >= 0, "a kind the volume does not have is refused" );
	hollowing_drag ( bench, view, { 3.2, 1.5, 0.5 }, { 3.2, 1.5, 0.5 }, 1 );
	report.expect ( made.selected != id && bench.doc.at == steps, "a click beside the volume lets go of it as always" );
	workshop::shell_act ( made, "voxels_brush mode=cut" );
	report.expect ( made.status.find ( "select a voxel volume" ) >= 0, "and without one the brush is refused" );
	play::carving_close ( );

}

void tests::hollowing_clicks_meet_the_cells ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	gui::node view;
	uint64_t id = hollowing_volume ( bench, "size=\"4 3 1\" kind=brick", view );

	if ( !report.expect ( id != 0, "a volume stands in the 3D scene view" ) )
		return;

	workshop::journal_remove ( bench.doc, id, "collider_3d" );
	workshop::shell_act ( made, stock::writer ( ).add ( "voxels_carve shape=box at=\"0 1.5 0\" size=\"1 1 2\" id=@" ).natural ( id ).get ( ) );

	uint64_t behind = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, behind, "mesh_3d.shape", "0" );
	workshop::journal_set ( bench.doc, behind, "position.value", "0 1.5 -3" );
	made.selected = 0;
	made.chosen.clear ( );
	hollowing_drag ( bench, view, { 1.7, 2.7, 0.5 }, { 1.7, 2.7, 0.5 }, 1 );
	report.expect ( made.selected == id, "a click on a corner selects a volume, with a collider or without" );
	made.selected = 0;
	made.chosen.clear ( );
	hollowing_drag ( bench, view, { 0.0, 1.5, -2.5 }, { 0.0, 1.5, -2.5 }, 1 );
	report.expect ( made.selected == behind, "and a click through a hole what stands behind it" );
	play::carving_close ( );

}

void tests::hollowing_kinds_go_by_name ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	gui::node view;
	uint64_t id = hollowing_volume ( bench, "size=\"4 3 1\" kind=brick", view );
	world::entity one = world::scenes_find ( bench.game, id );
	int32_t whole = carving_cells ( bench.game, one );

	if ( !report.expect ( id != 0, "a volume stands in the 3D scene view" ) )
		return;

	workshop::journal_remove ( bench.doc, id, "collider_3d" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	if ( !report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Brick" ) != nullptr, "the inspector shows a volume's kind by name" ) )
		return;

	shell_click ( made, gui::node_kind::CHOICE, "Brick" );
	report.expect ( made.ui.popup_options.count ( ) == 6 && made.ui.popup_options [ 0 ] == "None" && made.ui.popup_options [ 3 ] == "Wood", "with every kind its kinds file has, and none" );
	made.ui.popup_done = made.ui.popup_id;
	made.ui.popup_pick = 3;
	made.ui.popup_id = 0;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Wood" ) != nullptr, "a pick is shown at once" );
	report.same ( hollowing_kind_count ( bench.game, one, 3 ), whole, "and the volume is made of it" );
	play::carving_close ( );

}

void tests::hollowing_paints_by_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	workshop::action_result made = workshop::actions_command ( registry, at, "voxels_add size=\"2 2 1\" kind=brick" );
	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );

	auto run = [ & ] ( const char* before ) {

		return workshop::actions_command ( registry, at, stock::writer ( ).add ( before ).add ( " id=" ).add ( made.value ).get ( ) );

	};

	report.expect ( run ( "voxels_carve shape=box at=\"0.5 1 0\" size=\"1 2 1\"" ).fine, "half of a volume is cut away" );
	report.expect ( run ( "voxels_paint shape=box at=\"0 1 0\" size=\"1 1 2\" kind=wood" ).fine, "and a box over its edge is painted" );
	report.same ( hollowing_kind_count ( bench.game, one, 3 ), 500, "where cells were they are wood" );
	report.same ( carving_cells ( bench.game, one ), 2000, "and where none were there are none" );
	report.expect ( !run ( "voxels_paint shape=box at=\"0 1 0\" size=\"1 1 2\" kind=wood" ).fine, "painting it again changes nothing" );
	report.expect ( !run ( "voxels_paint shape=box at=\"0 1 0\" size=\"1 1 2\" kind=none" ).fine, "and nothing is painted with none" );
	play::carving_close ( );

}

void tests::hollowing_tests ( suite& into ) {

	into.add ( "hollowing_brush_cuts_along_a_drag", hollowing_brush_cuts_along_a_drag );
	into.add ( "hollowing_brush_fills_and_paints", hollowing_brush_fills_and_paints );
	into.add ( "hollowing_brush_builds_in_an_empty_volume", hollowing_brush_builds_in_an_empty_volume );
	into.add ( "hollowing_brush_follows_a_turned_volume", hollowing_brush_follows_a_turned_volume );
	into.add ( "hollowing_brush_is_put_down", hollowing_brush_is_put_down );
	into.add ( "hollowing_clicks_meet_the_cells", hollowing_clicks_meet_the_cells );
	into.add ( "hollowing_kinds_go_by_name", hollowing_kinds_go_by_name );
	into.add ( "hollowing_paints_by_action", hollowing_paints_by_action );

}