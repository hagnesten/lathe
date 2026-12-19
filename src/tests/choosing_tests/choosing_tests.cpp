#include "tests/choosing_tests/choosing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/choosing/choosing.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/inspector/inspector.h"
#include "play/drawing/drawing.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::choosing_frame ( workshop::shell& made, float x, float y, bool down, bool shift, bool control ) {

	gui::pointer_state pointer;

	pointer.x = x;
	pointer.y = y;
	pointer.inside = true;
	pointer.down = down;
	pointer.shift = shift;
	pointer.control = control;
	workshop::shell_frame ( made, 1280.0f, 720.0f, pointer );

}

bool tests::choosing_near ( double a, double b ) {

	return stock::abs ( a - b ) < 0.001;

}

void tests::choosing_actions_select_destroy_and_group ( check& report ) {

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

	uint64_t left = workshop::journal_create ( bench.doc );
	uint64_t right = workshop::journal_create ( bench.doc );
	uint64_t lone = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, left, "position.value", "1 0 0" );
	workshop::journal_set ( bench.doc, right, "position.value", "3 2 0" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );

	stock::text both ( stock::writer ( ).add ( "selection_set ids=\"@" ).natural ( left ).add ( " @" ).natural ( right ).add ( "\"" ).get ( ) );

	workshop::shell_act ( made, both.get ( ) );
	report.expect ( made.chosen.count ( ) == 2 && made.selected == right && made.status == "2 entities selected", "selection_set picks several at once, the last the one shown" );
	report.expect ( !workshop::actions_command ( registry, at, "selection_set ids=@12345" ).fine && made.chosen.count ( ) == 2, "an id that is not in the document is refused" );

	int32_t steps = bench.doc.steps.count ( );

	report.expect ( workshop::shell_shortcut ( made, "Ctrl+G" ) && bench.doc.steps.count ( ) == steps + 1 && made.chosen.count ( ) == 1, made.status.get ( ) );

	uint64_t group = made.selected;
	world::entity holder = world::scenes_find ( bench.game, group );
	world::placed_transform middle = play::drawing_place ( bench.game, holder );
	world::placed_transform first = play::drawing_place ( bench.game, world::scenes_find ( bench.game, left ) );
	world::placed_transform second = play::drawing_place ( bench.game, world::scenes_find ( bench.game, right ) );

	report.expect ( holder.valid ( ) && choosing_near ( middle.position.x, 2.0 ) && choosing_near ( middle.position.y, 1.0 ) && choosing_near ( first.position.x, 1.0 ) && choosing_near ( second.position.y, 2.0 ) && choosing_near ( shell_x ( bench.game, left ), -1.0 ), "Ctrl+G makes a group in their middle, each staying where it stood, as one step" );

	workshop::shell_act ( made, "edit_undo" );
	report.expect ( !world::scenes_find ( bench.game, group ).valid ( ) && choosing_near ( shell_x ( bench.game, left ), 1.0 ), "and undo takes the group away again" );

	stock::text three ( stock::writer ( ).add ( "selection_set ids=\"@" ).natural ( left ).add ( ",@" ).natural ( right ).add ( ",@" ).natural ( lone ).add ( "\"" ).get ( ) );

	workshop::shell_act ( made, three.get ( ) );
	steps = bench.doc.steps.count ( );
	int32_t place = bench.doc.at;
	bool ran = workshop::shell_shortcut ( made, "Delete" );

	report.expect ( ran && made.log.back ( ).starts ( "selection_destroy: destroyed 3 entities" ) && bench.doc.at == place + 1 && !world::scenes_find ( bench.game, lone ).valid ( ) && made.selected == 0 && made.chosen.empty ( ), "Delete with several selected destroys them all through selection_destroy, one step" );

	workshop::shell_act ( made, "edit_undo" );

	uint64_t parent = workshop::journal_create ( bench.doc );
	uint64_t child = workshop::journal_create ( bench.doc );

	workshop::journal_move ( bench.doc, child, parent, 0 );

	stock::text alone ( stock::writer ( ).add ( "selection_set ids=\"@" ).natural ( parent ).add ( " @" ).natural ( left ).add ( "\"" ).get ( ) );

	workshop::shell_act ( made, alone.get ( ) );
	steps = bench.doc.steps.count ( );
	report.expect ( !workshop::actions_command ( registry, *made.at, "selection_destroy" ).fine && bench.doc.steps.count ( ) == steps && world::scenes_find ( bench.game, left ).valid ( ), "a parent whose child is not selected is refused before anything is destroyed" );

}

void tests::choosing_hierarchy_takes_control_and_shift ( check& report ) {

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

	const char* names [ 3 ] = { "Apple", "Bread", "Cheese" };
	uint64_t ids [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		ids [ i ] = workshop::journal_create ( bench.doc );
		workshop::journal_set ( bench.doc, ids [ i ], "name.value", stock::text ( stock::writer ( ).letter ( '"' ).add ( names [ i ] ).letter ( '"' ).get ( ) ).get ( ) );

	}

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node rows [ 3 ];

	for ( int32_t i = 0; i < 3; i++ ) {

		const gui::node* found = shell_node ( made, gui::node_kind::SELECTABLE, names [ i ] );

		if ( !report.expect ( found != nullptr, "each entity has a row" ) )
			return;

		rows [ i ] = *found;

	}

	float cx [ 3 ] = { };
	float cy [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		cx [ i ] = rows [ i ].x + rows [ i ].width * 0.5f;
		cy [ i ] = rows [ i ].y + rows [ i ].height * 0.5f;

	}

	choosing_frame ( made, cx [ 0 ], cy [ 0 ], false, false, false );
	choosing_frame ( made, cx [ 0 ], cy [ 0 ], true, false, false );
	choosing_frame ( made, cx [ 0 ], cy [ 0 ], false, false, false );
	choosing_frame ( made, cx [ 2 ], cy [ 2 ], false, false, true );
	choosing_frame ( made, cx [ 2 ], cy [ 2 ], true, false, true );
	choosing_frame ( made, cx [ 2 ], cy [ 2 ], false, false, true );
	report.expect ( made.chosen.count ( ) == 2 && workshop::choosing_has ( made, ids [ 0 ] ) && workshop::choosing_has ( made, ids [ 2 ] ) && made.selected == ids [ 2 ] && made.status == "2 entities selected", "Ctrl and a click adds a row to the selection" );

	choosing_frame ( made, cx [ 0 ], cy [ 0 ], false, false, false );
	choosing_frame ( made, cx [ 0 ], cy [ 0 ], false, true, false );
	choosing_frame ( made, cx [ 0 ], cy [ 0 ], true, true, false );
	choosing_frame ( made, cx [ 0 ], cy [ 0 ], false, true, false );
	report.expect ( made.chosen.count ( ) == 3 && made.selected == ids [ 0 ], "Shift and a click takes every row between" );

	choosing_frame ( made, cx [ 1 ], cy [ 1 ], false, false, true );
	choosing_frame ( made, cx [ 1 ], cy [ 1 ], true, false, true );
	choosing_frame ( made, cx [ 1 ], cy [ 1 ], false, false, true );
	report.expect ( made.chosen.count ( ) == 2 && !workshop::choosing_has ( made, ids [ 1 ] ), "Ctrl and a click on a selected row takes it out" );

	choosing_frame ( made, cx [ 1 ], cy [ 1 ], false, false, false );
	choosing_frame ( made, cx [ 1 ], cy [ 1 ], true, false, false );
	choosing_frame ( made, cx [ 1 ], cy [ 1 ], false, false, false );
	report.expect ( made.chosen.count ( ) == 1 && made.selected == ids [ 1 ], "and a plain click selects one alone" );

}

void tests::choosing_scene_view_boxes_adds_and_moves_many ( check& report ) {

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

	uint64_t west = workshop::journal_create ( bench.doc );
	uint64_t east = workshop::journal_create ( bench.doc );
	uint64_t north = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, west, "position.value", "-3 0 0" );
	workshop::journal_set ( bench.doc, east, "position.value", "3 0 0" );
	workshop::journal_set ( bench.doc, north, "position.value", "0 3 0" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is shown" ) )
		return;

	gui::node view = *found;
	float ax = 0.0f;
	float ay = 0.0f;
	float bx = 0.0f;
	float by = 0.0f;
	float wx = 0.0f;
	float wy = 0.0f;
	float nx = 0.0f;
	float ny = 0.0f;

	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, -4.0, 1.0, ax, ay );
	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 4.0, -1.0, bx, by );
	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, -3.0, 0.0, wx, wy );
	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 0.0, 3.0, nx, ny );

	choosing_frame ( made, ax, ay, false, false, false );
	choosing_frame ( made, ax, ay, true, false, false );
	choosing_frame ( made, ( ax + bx ) * 0.5f, ( ay + by ) * 0.5f, true, false, false );
	report.expect ( made.band.active, "a drag that starts on nothing draws a box" );

	choosing_frame ( made, bx, by, true, false, false );
	choosing_frame ( made, bx, by, false, false, false );
	report.expect ( made.chosen.count ( ) == 2 && workshop::choosing_has ( made, west ) && workshop::choosing_has ( made, east ) && !made.band.active, "letting go selects what the box holds" );

	choosing_frame ( made, nx, ny, false, true, false );
	choosing_frame ( made, nx, ny, true, true, false );
	choosing_frame ( made, nx, ny, false, true, false );
	report.expect ( made.chosen.count ( ) == 3, "Shift and a click adds one more" );

	float ex = 0.0f;
	float ey = 0.0f;

	workshop::views_scene_to_screen ( made.camera, view.x, view.y, view.width, view.height, 3.0, 0.0, ex, ey );
	choosing_frame ( made, ex, ey, false, true, false );
	choosing_frame ( made, ex, ey, true, true, false );
	choosing_frame ( made, ex, ey, false, true, false );
	report.expect ( made.chosen.count ( ) == 2 && !workshop::choosing_has ( made, east ), "and on a selected one takes it out" );

	float unit = static_cast < float > ( made.camera.scale );
	int32_t steps = bench.doc.steps.count ( );

	choosing_frame ( made, wx, wy, false, false, false );
	choosing_frame ( made, wx, wy, true, false, false );
	choosing_frame ( made, wx + unit * 0.5f, wy, true, false, false );
	choosing_frame ( made, wx + unit, wy, true, false, false );
	choosing_frame ( made, wx + unit, wy, false, false, false );
	report.expect ( choosing_near ( shell_x ( bench.game, west ), -2.0 ) && choosing_near ( shell_x ( bench.game, north ), 1.0 ) && choosing_near ( shell_x ( bench.game, east ), 3.0 ) && bench.doc.steps.count ( ) == steps + 1 && bench.doc.steps.back ( ).title == "Move entities", "dragging one moves every selected one with it, one step" );

}

void tests::choosing_inspector_edits_every_selected ( check& report ) {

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

	uint64_t first = workshop::journal_create ( bench.doc );
	uint64_t second = workshop::journal_create ( bench.doc );
	uint64_t bare = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, first, "position.value", "1 2 0" );
	workshop::journal_set ( bench.doc, second, "position.value", "5 6 0" );
	workshop::journal_set ( bench.doc, bare, "position.value", "9 9 0" );
	workshop::journal_set ( bench.doc, first, "shape_2d.color", "1 0 0 1" );
	workshop::journal_set ( bench.doc, second, "shape_2d.color", "1 0 0 1" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "selection_set ids=\"@" ).natural ( first ).add ( " @" ).natural ( second ).add ( "\"" ).get ( ) ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	int32_t dashes = 0;

	for ( const gui::node& one : made.ui.nodes )
		dashes += one.kind == gui::node_kind::FIELD && one.words == INSPECTOR_MIXED ? 1 : 0;

	report.expect ( shell_node ( made, gui::node_kind::TEXT, "2 entities" ) && shell_node ( made, gui::node_kind::TEXT, "Shape 2D" ) && dashes == 2, "the inspector edits both, a dash where their values differ" );

	const gui::node* found = nullptr;

	for ( const gui::node& one : made.ui.nodes )
		if ( !found && one.kind == gui::node_kind::FIELD && one.words == INSPECTOR_MIXED )
			found = &one;

	if ( !report.expect ( found != nullptr, "the position's x is a dash" ) )
		return;

	gui::node x = *found;
	int32_t steps = bench.doc.steps.count ( );

	shell_frame_at ( made, &x, false );
	shell_frame_at ( made, &x, true );
	shell_frame_at ( made, &x, false );

	for ( int32_t i = 0; i < 3; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &x, false );

	}

	made.ui.keys.typed = stock::text ( "3" );
	shell_frame_at ( made, &x, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &x, false );
	report.expect ( choosing_near ( shell_x ( bench.game, first ), 3.0 ) && choosing_near ( shell_x ( bench.game, second ), 3.0 ) && choosing_near ( shell_y ( bench.game, first ), 2.0 ) && choosing_near ( shell_y ( bench.game, second ), 6.0 ) && bench.doc.steps.count ( ) == steps + 1, "typing in one part sets that part on every one, each keeping its other parts, one step" );

	workshop::shell_act ( made, "selection_field_set field=shape_2d.color values=\"0 1 0 1\"" );
	report.expect ( journal_text ( bench ).find ( "shape_2d.color 0.0 1.0 0.0 1.0" ) >= 0 && bench.doc.steps.count ( ) == steps + 2 && journal_text ( bench ).find ( "shape_2d.color 1.0 0.0 0.0 1.0" ) < 0, "a whole field is set on every one at once" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "selection_set ids=\"@" ).natural ( first ).add ( " @" ).natural ( bare ).add ( "\"" ).get ( ) ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Position" ) && !shell_node ( made, gui::node_kind::TEXT, "Shape 2D" ), "only the components every selected one has are shown" );

	workshop::shell_act ( made, "selection_component_add type=sprite_2d" );
	report.expect ( made.status == "added sprite_2d to 2 entities", made.status.get ( ) );

	workshop::shell_act ( made, "selection_component_remove type=sprite_2d" );
	report.expect ( made.status == "removed sprite_2d from 2 entities" && !workshop::actions_command ( registry, *made.at, "selection_field_set field=position.nothing values=1" ).fine && !workshop::actions_command ( registry, *made.at, "selection_field_set field=position.value part=7 values=1" ).fine, "components come and go on every one, and a field or part that does not exist is refused" );

}

void tests::choosing_table_lists_rows_and_edits_cells ( check& report ) {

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

	const char* colors [ 3 ] = { "1 0 0 1", "0 1 0 1", "0 0 1 1" };
	const char* names [ 3 ] = { "\"Red\"", "\"Green\"", "\"Blue\"" };
	uint64_t ids [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		ids [ i ] = workshop::journal_create ( bench.doc );
		workshop::journal_set ( bench.doc, ids [ i ], "name.value", names [ i ] );
		workshop::journal_set ( bench.doc, ids [ i ], "shape_2d.color", colors [ i ] );

	}

	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.table_type = stock::text ( "shape_2d" );
	workshop::shell_act ( made, "view_show view=table" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made, gui::node_kind::SELECTABLE, "Red" ) && shell_node ( made, gui::node_kind::SELECTABLE, "Blue" ) && shell_field ( made, "0.0 1.0 0.0 1.0" ) && shell_node ( made, gui::node_kind::TEXT, "3 entities have it" ), "with one or none selected, the table lists every entity that has the component, a row each" );

	const gui::node* found = shell_field ( made, "0.0 1.0 0.0 1.0" );

	if ( !found )
		return;

	gui::node cell = *found;
	int32_t steps = bench.doc.steps.count ( );

	shell_frame_at ( made, &cell, false );
	shell_frame_at ( made, &cell, true );
	shell_frame_at ( made, &cell, false );

	for ( int32_t i = 0; i < 16; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &cell, false );

	}

	made.ui.keys.typed = stock::text ( "0.5 0.5 0.5 1" );
	shell_frame_at ( made, &cell, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &cell, false );

	stock::text text = journal_text ( bench );

	report.expect ( text.find ( "shape_2d.color 0.5 0.5 0.5 1.0" ) >= 0 && text.find ( "shape_2d.color 1.0 0.0 0.0 1.0" ) >= 0 && bench.doc.steps.count ( ) == steps + 1, "a cell edits that one entity's field, one step" );

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "selection_set ids=\"@" ).natural ( ids [ 0 ] ).add ( " @" ).natural ( ids [ 2 ] ).add ( "\"" ).get ( ) ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	int32_t greens = 0;

	for ( const gui::node& one : made.ui.nodes )
		greens += one.kind == gui::node_kind::SELECTABLE && one.words == "Green" ? 1 : 0;

	report.expect ( shell_node ( made, gui::node_kind::TEXT, "2 selected entities" ) && greens == 1, "with several selected, it lists just those, the hierarchy still showing every one" );

}

void tests::choosing_tests ( suite& into ) {

	into.add ( "choosing_actions_select_destroy_and_group", choosing_actions_select_destroy_and_group );
	into.add ( "choosing_hierarchy_takes_control_and_shift", choosing_hierarchy_takes_control_and_shift );
	into.add ( "choosing_scene_view_boxes_adds_and_moves_many", choosing_scene_view_boxes_adds_and_moves_many );
	into.add ( "choosing_inspector_edits_every_selected", choosing_inspector_edits_every_selected );
	into.add ( "choosing_table_lists_rows_and_edits_cells", choosing_table_lists_rows_and_edits_cells );

}