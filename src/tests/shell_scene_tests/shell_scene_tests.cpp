#include "tests/shell_scene_tests/shell_scene_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/views/scene/scene.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"

void tests::shell_scene_view_selects_and_moves ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t two = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "2 1 0" );
	shell_bench_open ( bench );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );
	const gui::node* tab = shell_node ( made, gui::node_kind::TAB, "Scene" );

	if ( !report.expect ( found && tab && tab->selected && workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::SCENE ) ), "the middle shows the scene view, with Scene and Game tabs" ) )
		return;

	gui::node view = *found;
	float middle_x = view.x + view.width * 0.5f;
	float middle_y = view.y + view.height * 0.5f;
	float ox = 0.0f;
	float oy = 0.0f;
	float origin_x = 0.0f;
	float origin_y = 0.0f;

	workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, 2.0, 1.0, ox, oy );
	workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, 0.0, 0.0, origin_x, origin_y );
	report.expect ( made.scene.camera.framed && ox < view.x + view.width && origin_x > view.x, "the view first frames the whole scene" );
	report.close ( made.scene.camera.x, 1.0, 0.01, "looking at its middle across" );
	report.close ( made.scene.camera.y, 0.5, 0.01, "and up" );

	float unit = static_cast < float > ( made.scene.camera.scale );
	int32_t steps = bench.doc.steps.count ( );

	shell_pointer ( made, ox, oy, false, false, 0.0f );
	shell_pointer ( made, ox, oy, true, false, 0.0f );
	report.expect ( made.selected == one && made.status.starts ( "Selected Entity" ), "a click on an entity selects it" );

	shell_pointer ( made, ox + unit * 0.5f, oy, true, false, 0.0f );
	shell_pointer ( made, ox + unit, oy + unit, true, false, 0.0f );
	shell_pointer ( made, ox + unit, oy + unit, false, false, 0.0f );
	report.close ( shell_x ( bench.game, one ), 3.0, 0.001, "dragging moves it across with the pointer" );
	report.close ( shell_y ( bench.game, one ), 0.0, 0.001, "and not up or down" );
	report.expect ( bench.doc.steps.count ( ) == steps + 1 && bench.doc.steps.back ( ).title == "Move entity", "the whole drag one step" );

	workshop::shell_act ( made, "edit_undo" );
	report.expect ( shell_x ( bench.game, one ) == 2.0 && shell_y ( bench.game, one ) == 1.0, "and undo puts it back" );

	shell_pointer ( made, origin_x, origin_y, false, false, 0.0f );
	shell_pointer ( made, origin_x, origin_y, true, false, 0.0f );
	shell_pointer ( made, origin_x, origin_y, false, false, 0.0f );
	report.expect ( made.selected == two && bench.doc.steps.count ( ) == steps + 1, "an entity with no position sits at the origin and is picked there; a click is not a move" );

	shell_pointer ( made, view.x + 10.0f, view.y + view.height - 10.0f, true, false, 0.0f );
	shell_pointer ( made, view.x + 10.0f, view.y + view.height - 10.0f, false, false, 0.0f );
	report.expect ( made.selected == 0, "a click on nothing clears the selection" );

	workshop::scene_camera before = made.scene.camera;

	shell_pointer ( made, middle_x, middle_y, false, false, 1.0f );
	report.expect ( made.scene.camera.scale > before.scale * 1.199 && made.scene.camera.scale < before.scale * 1.201 && made.scene.camera.x > before.x - 0.001 && made.scene.camera.x < before.x + 0.001, "the wheel zooms about the pointer" );

	before = made.scene.camera;
	shell_pointer ( made, middle_x, middle_y, false, true, 0.0f );
	shell_pointer ( made, middle_x + static_cast < float > ( before.scale ), middle_y, false, true, 0.0f );
	shell_pointer ( made, middle_x + static_cast < float > ( before.scale ), middle_y, false, false, 0.0f );
	report.expect ( made.scene.camera.x > before.x - 1.001 && made.scene.camera.x < before.x - 0.999 && made.scene.camera.y == before.y, "dragging with the other button pans" );

}

void tests::shell_scene_view_picks_what_it_draws ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t floor = workshop::journal_create ( bench.doc );
	uint64_t wall = workshop::journal_create ( bench.doc );
	uint64_t coin = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, floor, "position.value", "0 0 -1" );
	workshop::journal_set ( bench.doc, floor, "scale.value", "20 12 1" );
	workshop::journal_set ( bench.doc, floor, "shape_2d.kind", "0" );
	workshop::journal_set ( bench.doc, wall, "position.value", "0 5 0" );
	workshop::journal_set ( bench.doc, wall, "scale.value", "20 0.5 1" );
	workshop::journal_set ( bench.doc, wall, "shape_2d.kind", "0" );
	workshop::journal_set ( bench.doc, coin, "position.value", "3 0 0" );
	workshop::journal_set ( bench.doc, coin, "scale.value", "0.5 0.5 1" );
	workshop::journal_set ( bench.doc, coin, "shape_2d.kind", "1" );
	shell_bench_open ( bench );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is shown" ) )
		return;

	gui::node view = *found;
	int32_t steps = bench.doc.steps.count ( );

	auto click = [ & ] ( double wx, double wy ) {

		float sx = 0.0f;
		float sy = 0.0f;

		workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, wx, wy, sx, sy );
		shell_pointer ( made, sx, sy, false, false, 0.0f );
		shell_pointer ( made, sx, sy, true, false, 0.0f );
		shell_pointer ( made, sx, sy, false, false, 0.0f );

	};

	click ( 8.0, 5.0 );
	report.expect ( made.selected == wall, "a click near the end of a long wall picks the wall, not only near its middle" );

	click ( 3.0, 0.0 );
	report.expect ( made.selected == coin, "where shapes overlap, the one drawn on top is picked" );

	click ( -7.0, -3.0 );
	report.expect ( made.selected == floor, "a click anywhere on a large shape picks it" );

	stock::list < play::drawing_item > order;

	made.selected = floor;
	workshop::views_scene_order ( made, bench.game, order );
	report.expect ( order.count ( ) == 3 && order [ 0 ].key == floor && order [ 2 ].key != floor, "the selected floor is still drawn first, so it does not cover what stands on it" );

	click ( 3.0, 0.0 );
	report.expect ( made.selected == coin && bench.doc.steps.count ( ) == steps, "and a click on the coin over it still picks the coin, moving nothing" );

}

void tests::shell_scene_view_grid_ends_far_out ( check& report ) {

	stock::list < double > lines;
	double far = 1.0e20;
	double nothing = 0.0;

	workshop::views_scene_grid_lines ( -2.5, 2.5, 1.0, 100, lines );
	report.expect ( lines.count ( ) == 6 && lines [ 0 ] == -3.0 && lines [ 5 ] == 2.0, "the grid has a line at each step across the view, from the one at or before its edge" );

	workshop::views_scene_grid_lines ( -1000.0, 1000.0, 1.0, 40, lines );
	report.same ( lines.count ( ), 40, "and no more lines than the view has room for" );

	workshop::views_scene_grid_lines ( far, far + 50.0, 1.0, 100, lines );
	report.expect ( lines.count ( ) >= 1 && lines.count ( ) <= 100, "far from the origin, where a step no longer changes the number, it ends instead of hanging the editor" );

	workshop::views_scene_grid_lines ( nothing / nothing, 1.0, 1.0, 100, lines );
	report.expect ( lines.empty ( ), "a view that is not a number draws no grid" );

	workshop::views_scene_grid_lines ( 1.0 / nothing, 1.0 / nothing, 1.0, 100, lines );
	report.expect ( lines.empty ( ), "nor does one at infinity" );

}

void tests::shell_scene_view_turns_and_sizes ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "0 0 0" );
	workshop::journal_set ( bench.doc, one, "scale.value", "2 2 1" );
	shell_bench_open ( bench );
	made.selected = one;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is there" ) )
		return;

	gui::node view = *found;
	world::entity it = world::scenes_find ( bench.game, one );
	float corners [ 8 ];
	float turn_x = 0.0f;
	float turn_y = 0.0f;
	float cx = 0.0f;
	float cy = 0.0f;
	float unit = static_cast < float > ( made.scene.camera.scale );
	int32_t steps = bench.doc.steps.count ( );

	workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, 0.0, 0.0, cx, cy );
	workshop::views_scene_handles ( made, bench.game, it, view.x, view.y, view.width, view.height, corners, turn_x, turn_y );
	report.expect ( turn_x == cx && turn_y < cy - unit && corners [ 4 ] > cx && corners [ 5 ] < cy, "the selected entity has a turn handle above it and handles on its corners" );

	shell_pointer_held ( made, turn_x, turn_y, false, false );
	shell_pointer_held ( made, turn_x, turn_y, true, false );
	shell_pointer_held ( made, cx + 100.0f, cy, true, false );
	shell_pointer_held ( made, cx + 100.0f, cy, false, false );

	float angle = 0.0f;

	it = world::scenes_find ( bench.game, one );
	stock::bytes_copy ( &angle, world::world_read ( bench.game, it, bench.game.types.rotation_2d ), 4 );
	report.expect ( angle < -1.5707f && angle > -1.5709f && bench.doc.steps.count ( ) == steps + 1 && bench.doc.steps.back ( ).title == "Turn entity", "dragging the turn handle to the right turns it a quarter clockwise, as one step" );

	workshop::shell_act ( made, "edit_undo" );
	shell_pointer_held ( made, turn_x, turn_y, false, true );
	shell_pointer_held ( made, turn_x, turn_y, true, true );
	shell_pointer_held ( made, cx + 76.0f, cy - 64.0f, true, true );
	shell_pointer_held ( made, cx + 76.0f, cy - 64.0f, false, true );
	it = world::scenes_find ( bench.game, one );
	stock::bytes_copy ( &angle, world::world_read ( bench.game, it, bench.game.types.rotation_2d ), 4 );
	report.expect ( angle < -0.7853f && angle > -0.7855f, "with Ctrl held the turn snaps to 15 degrees" );

	workshop::shell_act ( made, "edit_undo" );
	shell_frame_at ( made, nullptr, false );
	it = world::scenes_find ( bench.game, one );
	workshop::views_scene_handles ( made, bench.game, it, view.x, view.y, view.width, view.height, corners, turn_x, turn_y );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], false, false );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], true, false );
	shell_pointer_held ( made, cx + 2.0f * unit, cy - 1.5f * unit, true, false );
	shell_pointer_held ( made, cx + 2.0f * unit, cy - 1.5f * unit, false, false );

	float size [ 3 ] = { };

	it = world::scenes_find ( bench.game, one );
	stock::bytes_copy ( size, world::world_read ( bench.game, it, bench.game.types.scale ), 12 );
	report.expect ( size [ 0 ] > 3.99f && size [ 0 ] < 4.01f && size [ 1 ] > 2.99f && size [ 1 ] < 3.01f && size [ 2 ] == 1.0f && bench.doc.steps.back ( ).title == "Size entity", "dragging a corner sizes it about its middle" );

	workshop::shell_act ( made, "edit_undo" );
	shell_frame_at ( made, nullptr, false );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], false, true );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], true, true );
	shell_pointer_held ( made, cx + 2.1f * unit, cy - 1.4f * unit, true, true );
	shell_pointer_held ( made, cx + 2.1f * unit, cy - 1.4f * unit, false, true );
	it = world::scenes_find ( bench.game, one );
	stock::bytes_copy ( size, world::world_read ( bench.game, it, bench.game.types.scale ), 12 );
	report.expect ( size [ 0 ] == 4.25f && size [ 1 ] == 2.75f, "and with Ctrl held to quarter units" );

	double step = workshop::views_scene_step ( made.scene.camera.scale );

	shell_pointer_held ( made, cx, cy, false, true );
	shell_pointer_held ( made, cx, cy, true, true );
	shell_pointer_held ( made, cx + static_cast < float > ( step * 0.6 ) * unit, cy - static_cast < float > ( step * 0.3 ) * unit, true, true );
	shell_pointer_held ( made, cx + static_cast < float > ( step * 0.6 ) * unit, cy - static_cast < float > ( step * 0.3 ) * unit, false, true );
	report.expect ( shell_x ( bench.game, one ) == step && shell_y ( bench.game, one ) == 0.0, "moving with Ctrl held snaps to the grid's step" );

}

void tests::shell_scene_view_sizes_panels_by_their_sprite ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "0 0 0" );
	workshop::journal_set ( bench.doc, one, "scale.value", "2 2 1" );
	workshop::journal_set ( bench.doc, one, "sprite_2d.size", "2 1" );
	workshop::journal_set ( bench.doc, one, "stretch_2d.art", "1 1" );
	shell_bench_open ( bench );
	made.selected = one;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	gui::node view;

	if ( !shell_take ( report, shell_node ( made, gui::node_kind::VIEWPORT, nullptr ), "the scene view", view ) )
		return;

	float corners [ 8 ];
	float turn_x = 0.0f;
	float turn_y = 0.0f;
	float to_x = 0.0f;
	float to_y = 0.0f;

	workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, 3.0, 1.5, to_x, to_y );
	workshop::views_scene_handles ( made, bench.game, world::scenes_find ( bench.game, one ), view.x, view.y, view.width, view.height, corners, turn_x, turn_y );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], false, false );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], true, false );
	shell_pointer_held ( made, to_x, to_y, true, false );
	shell_pointer_held ( made, to_x, to_y, false, false );

	lathe::sprite_2d shown;
	stock::vector3 scale;
	world::entity it = world::scenes_find ( bench.game, one );

	world::cells_read ( bench.game, it, bench.game.types.sprite_2d, shown );
	stock::bytes_copy ( &scale, world::world_read ( bench.game, it, bench.game.types.scale ), 12 );
	report.expect ( stock::abs ( shown.size.x - 3.0f ) < 0.01f && stock::abs ( shown.size.y - 1.5f ) < 0.01f, "dragging a panel's corner gives its sprite another size" );
	report.expect ( scale.x == 2.0f && scale.y == 2.0f && bench.doc.steps.back ( ).title == "Size entity", "and leaves its scale, so its edges keep their width" );

}

void tests::shell_scene_view_boxes_what_is_drawn ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t hill = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "position.value", "0 0 0" );
	workshop::journal_set ( bench.doc, one, "sprite_2d.size", "4 2" );
	workshop::journal_set ( bench.doc, one, "sprite_2d.pivot", "0 0.5" );
	workshop::journal_set ( bench.doc, hill, "position.value", "0 -4 0" );
	workshop::journal_set ( bench.doc, hill, "outline_2d.count", "4" );
	workshop::journal_set ( bench.doc, hill, "scale.value", "6 1 1" );
	workshop::journal_set ( bench.doc, hill, "ribbon_2d.width", "0.5" );
	shell_bench_open ( bench );
	made.selected = one;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is there" ) )
		return;

	gui::node view = *found;
	const double places [ 5 ] [ 2 ] = { { 3.8, 0.9 }, { 0.2, -0.9 }, { -0.4, 0.0 }, { 2.8, -4.3 }, { 2.8, -5.0 } };
	const uint64_t wanted [ 5 ] = { one, one, 0, hill, 0 };

	for ( int32_t i = 0; i < 5; i++ ) {

		float sx = 0.0f;
		float sy = 0.0f;

		workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, places [ i ] [ 0 ], places [ i ] [ 1 ], sx, sy );
		report.same ( static_cast < int64_t > ( workshop::views_scene_pick ( made, bench.game, view.x, view.y, view.width, view.height, sx, sy ) ), static_cast < int64_t > ( wanted [ i ] ), "a click picks what is drawn there, by its size and pivot" );

	}

	world::entity it = world::scenes_find ( bench.game, one );
	float corners [ 8 ];
	float turn_x = 0.0f;
	float turn_y = 0.0f;
	float cx = 0.0f;
	float cy = 0.0f;
	float unit = static_cast < float > ( made.scene.camera.scale );
	float size [ 3 ] = { };

	workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, 0.0, 0.0, cx, cy );
	workshop::views_scene_handles ( made, bench.game, it, view.x, view.y, view.width, view.height, corners, turn_x, turn_y );
	report.expect ( stock::abs ( corners [ 0 ] - cx ) < 0.01f && stock::abs ( corners [ 4 ] - cx - 4.0f * unit ) < 0.01f && stock::abs ( corners [ 5 ] - cy + unit ) < 0.01f && turn_x == cx, "the handles stand on the picture's corners, and the turn handle over its pivot" );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], false, false );
	shell_pointer_held ( made, corners [ 4 ], corners [ 5 ], true, false );
	shell_pointer_held ( made, cx + 6.0f * unit, cy - 2.0f * unit, true, false );
	shell_pointer_held ( made, cx + 6.0f * unit, cy - 2.0f * unit, false, false );
	it = world::scenes_find ( bench.game, one );
	stock::bytes_copy ( size, world::world_read ( bench.game, it, bench.game.types.scale ), 12 );
	report.expect ( size [ 0 ] > 1.49f && size [ 0 ] < 1.51f && size [ 1 ] > 1.99f && size [ 1 ] < 2.01f, "a dragged corner follows the pointer" );

}

void tests::shell_scene_tests ( suite& into ) {

	into.add ( "shell_scene_view_selects_and_moves", shell_scene_view_selects_and_moves );
	into.add ( "shell_scene_view_turns_and_sizes", shell_scene_view_turns_and_sizes );
	into.add ( "shell_scene_view_sizes_panels_by_their_sprite", shell_scene_view_sizes_panels_by_their_sprite );
	into.add ( "shell_scene_view_boxes_what_is_drawn", shell_scene_view_boxes_what_is_drawn );
	into.add ( "shell_scene_view_picks_what_it_draws", shell_scene_view_picks_what_it_draws );
	into.add ( "shell_scene_view_grid_ends_far_out", shell_scene_view_grid_ends_far_out );

}