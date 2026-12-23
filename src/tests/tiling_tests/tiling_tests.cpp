#include "tests/tiling_tests/tiling_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "play/tiling/tiling.h"
#include "play/drawing/drawing.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/palette/palette.h"
#include "workshop/views/scene/scene.h"
#include "workshop/actions/actions.h"
#include "workshop/shell/shell.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "play/bodies/bodies.h"
#include "stock/math/scalar/scalar.h"
#include "world/resources/resources.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "world/types/types.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::tiling_map_make ( world::world& game, uint32_t width, uint32_t height, const char* picture ) {

	world::entity one = drawing_entity ( game, 0.0, 0.0, 0.0 );
	lathe::tile_map_2d map;
	world::store_handle path;

	map.width = width;
	map.height = height;
	map.columns = 4;
	map.rows = 2;

	uint8_t* cell = world::world_add ( game, one, game.types.tile_map_2d );

	stock::bytes_copy ( cell, &map, sizeof ( lathe::tile_map_2d ) );

	if ( picture ) {

		world::store_text_set ( game.data, path, picture );
		stock::bytes_copy ( cell, &path, 8 );

	}

	return one;

}

void tests::tiling_types_match_the_sdk ( check& report ) {

	world::world game;
	lathe::tile_map_2d look;

	world::world_start ( game );

	const world::type_record* tiles = world::types_at ( game.types, game.types.tile_map_2d );

	stock::writer said;

	said.add ( "tile_map_2d has the SDK's layout: " ).number ( tiles ? tiles->size : -1 ).add ( " bytes here, " ).number ( static_cast < int64_t > ( sizeof ( lathe::tile_map_2d ) ) ).add ( " in the SDK" );
	report.expect ( tiles && tiles->size == static_cast < int32_t > ( sizeof ( lathe::tile_map_2d ) ) && tiles->size == TYPES_TILE_MAP_2D_SIZE, said.get ( ) );
	report.expect ( tiles && stock::bytes_equal ( tiles->defaults.data ( ) + 16, reinterpret_cast < const uint8_t* > ( &look ) + 16, 42 ) && stock::bytes_equal ( tiles->defaults.data ( ) + 72, reinterpret_cast < const uint8_t* > ( &look ) + 72, 16 ), "and its defaults: white, one-unit cells, a one-cell sheet and a map sixteen square cells each way, its art the size of a cell" );

}

void tests::tiling_cells_paint_and_read_back ( check& report ) {

	world::world game;
	play::tiling_map map;

	world::world_start ( game );

	world::entity one = tiling_map_make ( game, 4, 3, "tiles.png" );

	report.expect ( play::tiling_read ( game, one, map ) && map.width == 4 && map.height == 3 && !map.cells && play::tiling_at ( map, 0, 0 ) == 0, "a new map has no cells stored and reads empty everywhere" );
	report.expect ( play::tiling_set ( game, one, 0, 0, 3 ) && play::tiling_set ( game, one, 3, 2, 7 ) && play::tiling_set ( game, one, 1, 2, 2 ), "cells inside the map are painted" );
	report.expect ( !play::tiling_set ( game, one, 4, 0, 1 ) && !play::tiling_set ( game, one, 0, 3, 1 ) && !play::tiling_set ( game, one, -1, 0, 1 ) && !play::tiling_set ( game, one, 0, 0, 70000 ), "cells outside it, and values past sixteen bits, are refused" );

	play::tiling_read ( game, one, map );
	report.expect ( map.stored_width == 4 && map.stored_height == 3 && play::tiling_at ( map, 0, 0 ) == 3 && play::tiling_at ( map, 3, 2 ) == 7 && play::tiling_at ( map, 1, 2 ) == 2 && play::tiling_at ( map, 2, 1 ) == 0, "and read back where they were painted" );

	uint32_t wider = 6;

	stock::bytes_copy ( world::world_write ( game, one, game.types.tile_map_2d ) + 48, &wider, 4 );
	report.expect ( play::tiling_set ( game, one, 5, 1, 4 ), "after the map is made wider, the new columns take paint" );

	play::tiling_read ( game, one, map );
	report.expect ( map.stored_width == 6 && play::tiling_at ( map, 0, 0 ) == 3 && play::tiling_at ( map, 3, 2 ) == 7 && play::tiling_at ( map, 5, 1 ) == 4, "and the cells already painted keep their places" );

	uint32_t narrower = 2;

	stock::bytes_copy ( world::world_write ( game, one, game.types.tile_map_2d ) + 48, &narrower, 4 );
	play::tiling_read ( game, one, map );
	report.expect ( play::tiling_at ( map, 3, 2 ) == 0 && play::tiling_at ( map, 0, 0 ) == 3, "a narrower map hides the cells past its edge" );

	stock::bytes_copy ( world::world_write ( game, one, game.types.tile_map_2d ) + 48, &wider, 4 );
	play::tiling_read ( game, one, map );
	report.expect ( play::tiling_at ( map, 3, 2 ) == 7, "and shows them again when widened, since nothing was thrown away" );
	report.expect ( play::tiling_set ( game, one, 0, 0, 0 ) && play::tiling_read ( game, one, map ) && play::tiling_at ( map, 0, 0 ) == 0, "painting zero erases a cell" );

	const world::type_record* tiles = world::types_at ( game.types, game.types.tile_map_2d );
	const uint8_t* cell = world::world_read ( game, one, game.types.tile_map_2d );
	world::entity fresh = tiling_map_make ( game, 2, 2, nullptr );

	report.expect ( tiles && workshop::views_field_buffer ( game, tiles->fields [ 1 ], cell + tiles->fields [ 1 ].offset ) == "40 bytes" && workshop::views_field_buffer ( game, tiles->fields [ 1 ], world::world_read ( game, fresh, game.types.tile_map_2d ) + tiles->fields [ 1 ].offset ) == "Empty", "the inspector shows the cells' size, not their bytes: a six by three map holds forty" );

}

void tests::tiling_cells_survive_a_scene_round_trip ( check& report ) {

	world::world game;
	world::world loaded;
	stock::lines_writer out;
	stock::text why;
	play::tiling_map map;

	world::world_start ( game );
	world::world_start ( loaded );

	world::entity one = tiling_map_make ( game, 5, 4, "art/tiles.png" );

	play::tiling_set ( game, one, 0, 0, 1 );
	play::tiling_set ( game, one, 4, 3, 9 );
	play::tiling_set ( game, one, 2, 1, 300 );
	world::scene_write ( game, out );

	stock::text written ( out.out.get ( ), out.out.size ( ) );

	report.expect ( written.find ( "tile_map_2d.cells" ) >= 0 && written.find ( "tile_map_2d.picture \"art/tiles.png\"" ) >= 0, written.get ( ) );

	if ( !report.expect ( world::scene_read ( loaded, written.get ( ), written.size ( ), why ), why.empty ( ) ? "the scene reads back" : why.get ( ) ) )
		return;

	world::entity back;

	for ( int32_t index = 0; index < loaded.entities.slots.count ( ) && !back.valid ( ); index++ ) {

		world::entity at = world::entities_at ( loaded.entities, static_cast < uint32_t > ( index ) );

		if ( at.valid ( ) && world::world_has ( loaded, at, loaded.types.tile_map_2d ) )
			back = at;

	}

	report.expect ( play::tiling_read ( loaded, back, map ) && play::tiling_at ( map, 0, 0 ) == 1 && play::tiling_at ( map, 4, 3 ) == 9 && play::tiling_at ( map, 2, 1 ) == 300 && play::tiling_at ( map, 1, 1 ) == 0 && map.picture && stock::text ( map.picture ) == "art/tiles.png", "the painted cells and the sheet come back from the scene file" );

}

void tests::tiling_draws_painted_cells_from_the_sheet ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	output.picture = drawing_picture_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity one = tiling_map_make ( game, 8, 4, "art/tiles.png" );

	play::tiling_set ( game, one, 0, 0, 1 );
	play::tiling_set ( game, one, 2, 1, 6 );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	if ( !report.expect ( seen.pictures.count ( ) == 2 && seen.shapes.empty ( ), "each painted cell is one picture, and empty cells draw nothing" ) )
		return;

	const code::module_picture& first = seen.pictures [ 1 ];
	const code::module_picture& second = seen.pictures [ 0 ];

	report.expect ( seen.picture_paths [ 0 ] == "art/tiles.png" && first.crisp, "cells come from the map's sheet, crisp unless smooth is on" );
	report.expect ( drawing_near ( first.center [ 0 ], 105.0f ) && drawing_near ( first.center [ 1 ], 45.0f ) && drawing_near ( first.size [ 0 ], 10.0f ) && drawing_near ( first.size [ 1 ], 10.0f ), "cell 0, 0 sits just up and right of the map's place, ten pixels square at ten pixels a unit" );
	report.expect ( drawing_near ( first.window [ 0 ], 0.0f ) && drawing_near ( first.window [ 1 ], 0.0f ) && drawing_near ( first.window [ 2 ], 0.25f ) && drawing_near ( first.window [ 3 ], 0.5f ), "value 1 is the sheet's first cell" );
	report.expect ( drawing_near ( second.center [ 0 ], 125.0f ) && drawing_near ( second.center [ 1 ], 35.0f ) && drawing_near ( second.window [ 0 ], 0.25f ) && drawing_near ( second.window [ 1 ], 0.5f ), "value 6 at column 2, row 1 is the second cell of the sheet's second row, two units right and one up" );

}

void tests::tiling_draws_only_cells_in_view ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;

	world::world_start ( game );
	output.given = &seen;
	output.picture = drawing_picture_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity one = tiling_map_make ( game, 200, 200, "art/tiles.png" );
	double place [ 3 ] = { -100.0, -100.0, 0.0 };

	stock::bytes_copy ( world::world_write ( game, one, game.types.position ), place, 24 );

	for ( int32_t y = 0; y < 200; y++ )
		for ( int32_t x = 0; x < 200; x++ )
			play::tiling_set ( game, one, x, y, 1 );

	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	stock::writer said;

	said.add ( "a 200 by 200 map seen twenty units across and ten high draws only the cells near the view: " ).number ( seen.pictures.count ( ) );
	report.expect ( seen.pictures.count ( ) >= 200 && seen.pictures.count ( ) <= 24 * 14, said.get ( ) );

}

void tests::tiling_finds_the_cell_under_a_point ( check& report ) {

	world::world game;
	play::tiling_map map;
	int32_t x = -1;
	int32_t y = -1;

	world::world_start ( game );

	world::entity one = tiling_map_make ( game, 10, 10, nullptr );
	world::placed_transform placed;

	placed.position = { 2.0, 1.0, 0.0 };
	placed.scale = { 2.0f, 2.0f, 1.0f };
	play::tiling_read ( game, one, map );
	report.expect ( play::tiling_cell_of ( map, placed, 2.5, 1.5, x, y ) && x == 0 && y == 0, "a point just inside the map's corner is in cell 0, 0" );
	report.expect ( play::tiling_cell_of ( map, placed, 9.9, 6.1, x, y ) && x == 3 && y == 2, "cells are two units wide when the map is scaled twice" );
	report.expect ( !play::tiling_cell_of ( map, placed, 1.9, 1.5, x, y ) && !play::tiling_cell_of ( map, placed, 22.5, 1.5, x, y ), "points left of the map or past its last column are in no cell" );

	const float half_turn [ 4 ] = { 0.0f, 0.0f, 0.70710678f, 0.70710678f };

	stock::bytes_copy ( &placed.rotation, half_turn, 16 );
	placed.scale = { 1.0f, 1.0f, 1.0f };
	report.expect ( play::tiling_cell_of ( map, placed, 1.5, 1.5, x, y ) && x == 0 && y == 0, "a map turned a quarter left has its first column running up from its place" );
	report.expect ( play::tiling_cell_of ( map, placed, -0.5, 4.5, x, y ) && x == 3 && y == 2, "and its rows running to the left" );

}

uint64_t tests::tiling_doc_map ( journal_bench& bench ) {

	uint64_t id = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, id, "position.value", "0 0 0" );
	workshop::journal_set ( bench.doc, id, "tile_map_2d.picture", "\"art/tiles.png\"" );
	workshop::journal_set ( bench.doc, id, "tile_map_2d.columns", "4" );
	workshop::journal_set ( bench.doc, id, "tile_map_2d.rows", "2" );
	workshop::journal_set ( bench.doc, id, "tile_map_2d.width", "8" );
	workshop::journal_set ( bench.doc, id, "tile_map_2d.height", "4" );

	return id;

}

void tests::tiling_actions_paint_and_fill_as_one_step_each ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	play::tiling_map map;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	uint64_t id = tiling_doc_map ( bench );
	uint64_t bare = workshop::journal_create ( bench.doc );
	world::entity one = world::scenes_find ( bench.game, id );
	stock::text named = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	int32_t steps = bench.doc.at;

	workshop::action_result painted = workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_paint id=" ).add ( named ).add ( " x=1 y=0 tile=3 width=4 height=2" ).get ( ) );

	play::tiling_read ( bench.game, one, map );
	report.expect ( painted.fine && play::tiling_at ( map, 1, 0 ) == 3 && play::tiling_at ( map, 4, 1 ) == 3 && play::tiling_at ( map, 0, 0 ) == 0 && play::tiling_at ( map, 5, 0 ) == 0 && bench.doc.at == steps + 1, painted.message.empty ( ) ? "tiles_paint lays a rectangle of one tile as one step" : painted.message.get ( ) );

	workshop::action_result filled = workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_fill id=" ).add ( named ).add ( " x=7 y=3 tile=5" ).get ( ) );

	play::tiling_read ( bench.game, one, map );
	report.expect ( filled.fine && filled.message == "filled 24 cells" && play::tiling_at ( map, 0, 0 ) == 5 && play::tiling_at ( map, 2, 1 ) == 3 && bench.doc.at == steps + 2, filled.message.empty ( ) ? "tiles_fill floods the joined empty cells around the painted ones" : filled.message.get ( ) );

	workshop::action_result island = workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_fill id=" ).add ( named ).add ( " x=2 y=1 tile=7" ).get ( ) );

	play::tiling_read ( bench.game, one, map );
	report.expect ( island.fine && island.message == "filled 8 cells" && play::tiling_at ( map, 4, 0 ) == 7 && play::tiling_at ( map, 5, 0 ) == 5, "a fill stays inside the cells holding the tile it started on" );

	workshop::actions_command ( registry, at, "edit_undo" );
	workshop::actions_command ( registry, at, "edit_undo" );
	play::tiling_read ( bench.game, one, map );
	report.expect ( play::tiling_at ( map, 0, 0 ) == 0 && play::tiling_at ( map, 2, 1 ) == 3, "undo takes a fill back whole" );

	workshop::actions_command ( registry, at, "edit_undo" );
	play::tiling_read ( bench.game, one, map );
	report.expect ( play::tiling_at ( map, 2, 1 ) == 0, "and the paint before it" );

	workshop::actions_command ( registry, at, "edit_redo" );
	play::tiling_read ( bench.game, one, map );
	report.expect ( play::tiling_at ( map, 2, 1 ) == 3, "redo lays it again" );

	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_paint id=" ).add ( named ).add ( " x=6 y=0 tile=1 width=4" ).get ( ) ).fine && !workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_fill id=" ).add ( named ).add ( " x=8 y=0 tile=1" ).get ( ) ).fine, "cells past the map's edge are refused" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_paint x=0 y=0 tile=1 id=@" ).natural ( bare ).get ( ) ).fine, "and an entity with no tile map" );

}

void tests::tiling_actions_blend_with_a_rules_file ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-tiles", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	play::tiling_map map;
	const char* grass = "lathe tiles 1\nblend \"grass\"\nfit 1 \"...\" \"1.1\" \"...\"\nfit 2 \"...\" \"0.1\" \"...\"\nfit 3 \"...\" \"1.0\" \"...\"\nfit 4 \"...\" \"...\" \"...\"\n";
	stock::text file = stock::path_join ( root, stock::text ( "land.tiles" ) );

	animation::shelf_root ( root );
	os::folder_create ( stock::path_join ( root, stock::text ( "project" ) ) );
	game.file = stock::path_join ( root, stock::text ( "project/test.project" ) );
	game.folder = stock::path_parent ( game.file );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	uint64_t id = tiling_doc_map ( bench );
	world::entity one = world::scenes_find ( bench.game, id );
	stock::text named = stock::text ( stock::writer ( ).add ( " id=@" ).natural ( id ).get ( ) );
	stock::text make = stock::text ( stock::writer ( ).add ( "tiles_rules path=land.tiles" ).add ( named ).get ( ) );
	workshop::action_result made = workshop::actions_command ( registry, at, make.get ( ) );

	report.expect ( made.fine && play::tiling_read ( bench.game, one, map ) && stock::text ( map.rules ) == "land.tiles" && play::tiling_rules ( map ), made.message.get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, make.get ( ) ).fine, "a rules file that is there is not written over" );
	os::file_replace ( file, grass, stock::length ( grass ) );
	play::tilework_forget ( stock::path_normalize ( file ) );
	workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_paint x=1 y=0 width=4 tile=1" ).add ( named ).get ( ) );
	play::tiling_read ( bench.game, one, map );
	report.expect ( play::tiling_at ( map, 1, 0 ) == 2 && play::tiling_at ( map, 2, 0 ) == 1 && play::tiling_at ( map, 4, 0 ) == 3, "tiles painted with one of a blend take the blend's ends and middle" );

	workshop::action_result same = workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_fill x=1 y=0 tile=4" ).add ( named ).get ( ) );
	workshop::action_result cleared = workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_fill x=1 y=0 tile=7" ).add ( named ).get ( ) );

	report.expect ( same.message == "filled 0 cells" && cleared.message == "filled 4 cells", "a fill takes a blend's cells as one, whichever of its tiles each shows" );
	workshop::actions_command ( registry, at, stock::writer ( ).add ( "tiles_fill x=0 y=0 tile=4" ).add ( named ).get ( ) );
	play::tiling_read ( bench.game, one, map );
	report.expect ( play::tiling_at ( map, 0, 0 ) == 4 && play::tiling_at ( map, 5, 0 ) == 2 && play::tiling_at ( map, 0, 1 ) == 2 && play::tiling_at ( map, 7, 1 ) == 3, "and one that lays a blend fits every cell to its neighbors" );
	play::tilework_close ( );
	animation::shelf_root ( stock::text ( ) );
	os::folder_remove_tree ( root );

}

void tests::tiling_brush_tools_switch_by_action ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::tile_brush brush;
	workshop::dock_layout layout;
	workshop::handle_choice handles;

	workshop::actions_builtin ( registry );
	report.expect ( !workshop::actions_command ( registry, at, "tiles_brush" ).fine, "the tile tools need the editor's window" );

	at.brush = &brush;
	at.layout = &layout;
	at.handles = &handles;
	report.expect ( workshop::actions_command ( registry, at, "tiles_brush" ).fine && brush.tool == BRUSHES_PAINT, "tiles_brush takes up the brush" );
	report.expect ( workshop::actions_command ( registry, at, "tiles_brush" ).fine && brush.tool == BRUSHES_NONE, "and again puts it down" );
	report.expect ( workshop::actions_command ( registry, at, "tiles_pick tile=4" ).fine && brush.tile == 4 && brush.tool == BRUSHES_PAINT, "picking a tile takes up the brush with it" );
	report.expect ( workshop::actions_command ( registry, at, "tiles_bucket" ).fine && brush.tool == BRUSHES_FILL && workshop::actions_command ( registry, at, "tiles_pick tile=2" ).fine && brush.tool == BRUSHES_FILL && brush.tile == 2, "the fill keeps its place when a tile is picked" );
	report.expect ( workshop::actions_command ( registry, at, "tiles_eraser" ).fine && brush.tool == BRUSHES_ERASE, "tiles_eraser takes up the eraser" );
	report.expect ( !workshop::actions_command ( registry, at, "tiles_pick tile=0" ).fine && brush.tile == 2, "tile 0 is no tile to pick" );
	report.expect ( workshop::actions_command ( registry, at, "tool_move" ).fine && brush.tool == BRUSHES_NONE, "the move tool puts the tile tools down" );

	const workshop::action_definition* brushing = workshop::actions_find ( registry, "tiles_brush" );
	const workshop::action_definition* erasing = workshop::actions_find ( registry, "tiles_eraser" );
	const workshop::action_definition* filling = workshop::actions_find ( registry, "tiles_bucket" );

	report.expect ( brushing && erasing && filling && brushing->shortcut == "B" && erasing->shortcut == "D" && filling->shortcut == "G", "with B, D and G as their keys" );

}

void tests::tiling_brush_strokes_paint_the_scene_view ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	play::tiling_map map;

	shell_bench_start ( bench );

	uint64_t id = tiling_doc_map ( bench );
	world::entity one = world::scenes_find ( bench.game, id );

	shell_bench_open ( bench );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is shown" ) )
		return;

	gui::node view = *found;

	made.selected = id;
	made.scene.camera.x = 4.0;
	made.scene.camera.y = 2.0;
	made.scene.camera.scale = 40.0;
	made.scene.camera.framed = true;
	shell_frame_at ( made, nullptr, false );

	float sx [ 3 ] = { };
	float sy [ 3 ] = { };
	const double points [ 3 ] [ 2 ] = { { 1.5, 1.5 }, { 3.5, 1.5 }, { 5.5, 1.5 } };

	for ( int32_t i = 0; i < 3; i++ )
		workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, points [ i ] [ 0 ], points [ i ] [ 1 ], sx [ i ], sy [ i ] );

	int32_t steps = bench.doc.at;

	workshop::shell_act ( made, "tiles_pick tile=3" );
	shell_pointer ( made, sx [ 0 ], sy [ 0 ], false, false, 0.0f );
	shell_pointer ( made, sx [ 0 ], sy [ 0 ], true, false, 0.0f );
	shell_pointer ( made, sx [ 2 ], sy [ 2 ], true, false, 0.0f );
	shell_pointer ( made, sx [ 2 ], sy [ 2 ], false, false, 0.0f );
	play::tiling_read ( bench.game, one, map );
	report.expect ( made.selected == id && play::tiling_at ( map, 1, 1 ) == 3 && play::tiling_at ( map, 3, 1 ) == 3 && play::tiling_at ( map, 5, 1 ) == 3 && play::tiling_at ( map, 6, 1 ) == 0 && play::tiling_at ( map, 1, 0 ) == 0, "a drag with the brush paints every cell along it, skipping none when the pointer jumps" );
	report.expect ( bench.doc.at == steps + 1, "and is one step" );

	workshop::shell_act ( made, "edit_undo" );
	play::tiling_read ( bench.game, one, map );
	report.expect ( play::tiling_at ( map, 3, 1 ) == 0, "which undo takes back whole" );

	workshop::shell_act ( made, "edit_redo" );
	workshop::shell_act ( made, "tiles_eraser" );
	shell_pointer ( made, sx [ 1 ], sy [ 1 ], true, false, 0.0f );
	shell_pointer ( made, sx [ 1 ], sy [ 1 ], false, false, 0.0f );
	play::tiling_read ( bench.game, one, map );
	report.expect ( play::tiling_at ( map, 3, 1 ) == 0 && play::tiling_at ( map, 2, 1 ) == 3, "a click with the eraser empties one cell" );

	workshop::shell_act ( made, "tiles_bucket" );
	workshop::shell_act ( made, "tiles_pick tile=2" );
	shell_pointer ( made, sx [ 0 ], sy [ 0 ] - 80.0f, true, false, 0.0f );
	shell_pointer ( made, sx [ 0 ], sy [ 0 ] - 80.0f, false, false, 0.0f );
	play::tiling_read ( bench.game, one, map );
	report.expect ( play::tiling_at ( map, 0, 0 ) == 2 && play::tiling_at ( map, 7, 3 ) == 2 && play::tiling_at ( map, 3, 1 ) == 2 && play::tiling_at ( map, 2, 1 ) == 3, "a click with the fill floods the empty cells, the erased one too" );

	play::tiling_read ( bench.game, one, map );

	workshop::palette_layout layout = workshop::views_palette_layout ( made, map, view.x, view.y, view.width, view.height );
	float px = 0.0f;
	float py = 0.0f;

	workshop::views_palette_swatch ( layout, 5, px, py );
	shell_pointer ( made, px + 4.0f, py + 4.0f, true, false, 0.0f );
	shell_pointer ( made, px + 4.0f, py + 4.0f, false, false, 0.0f );
	play::tiling_read ( bench.game, one, map );
	stock::writer said;

	said.add ( "the palette in the corner shows the sheet's eight tiles, and a click on one picks it, painting nothing under it: shown " ).number ( layout.shown ? 1 : 0 ).add ( ", " ).number ( layout.count ).add ( " tiles, tile " ).number ( made.scene.brush.tile ).add ( ", view " ).number ( static_cast < int64_t > ( view.width ) ).letter ( 'x' ).number ( static_cast < int64_t > ( view.height ) ).add ( ", swatch at " ).number ( static_cast < int64_t > ( px ) ).letter ( ' ' ).number ( static_cast < int64_t > ( py ) );
	report.expect ( layout.shown && layout.count == 8 && made.scene.brush.tile == 6 && play::tiling_at ( map, 0, 0 ) == 2, said.get ( ) );

	workshop::shell_act ( made, "tool_move" );
	report.expect ( made.scene.brush.tool == BRUSHES_NONE, "the move tool puts the brush down again" );

}

void tests::tiling_solid_cells_merge_into_few_boxes ( check& report ) {

	world::world game;
	play::tiling_map map;
	stock::list < play::tiling_rect > rects;

	world::world_start ( game );

	world::entity one = tiling_map_make ( game, 6, 4, "art/tiles.png" );

	for ( int32_t y = 0; y < 2; y++ )
		for ( int32_t x = 0; x < 6; x++ )
			play::tiling_set ( game, one, x, y, 1 + static_cast < uint32_t > ( x % 3 ) );

	play::tiling_set ( game, one, 0, 3, 4 );
	play::tiling_set ( game, one, 1, 3, 4 );
	play::tiling_set ( game, one, 5, 3, 2 );
	play::tiling_read ( game, one, map );
	play::tiling_solid_rects ( map, nullptr, rects );

	int32_t area = 0;
	bool exact = true;

	for ( const play::tiling_rect& rect : rects ) {

		area += rect.width * rect.height;

		for ( int32_t y = rect.y; y < rect.y + rect.height; y++ )
			for ( int32_t x = rect.x; x < rect.x + rect.width; x++ )
				exact = exact && play::tiling_at ( map, x, y ) != 0;

	}

	report.expect ( rects.count ( ) == 3 && area == 15 && exact && rects [ 0 ].width == 6 && rects [ 0 ].height == 2, "two full rows of any tiles become one box, and the rest a box for each run, covering every painted cell and no empty one" );

	stock::list < stock::vector3d > lines;
	uint8_t* cell = world::world_write ( game, one, game.types.tile_map_2d );

	report.expect ( !play::bodies_collider_lines ( game, one, lines ), "a map that is not solid has no collider to outline" );

	cell [ 57 ] = 1;
	report.expect ( play::bodies_collider_lines ( game, one, lines ) && lines.count ( ) == 24, "a solid one outlines each of its boxes in the scene view" );

}

void tests::tiling_solid_maps_hold_bodies_up ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	world::entity ground = tiling_map_make ( game, 20, 2, "art/tiles.png" );
	world::entity water = tiling_map_make ( game, 4, 1, "art/tiles.png" );
	const double ground_at [ 3 ] = { -10.0, -2.0, 0.0 };
	const double water_at [ 3 ] = { 20.0, -1.0, 0.0 };

	stock::bytes_copy ( world::world_write ( game, ground, game.types.position ), ground_at, 24 );
	stock::bytes_copy ( world::world_write ( game, water, game.types.position ), water_at, 24 );

	for ( int32_t x = 0; x < 20; x++ ) {

		play::tiling_set ( game, ground, x, 0, 2 );
		play::tiling_set ( game, ground, x, 1, 1 );

	}

	for ( int32_t x = 0; x < 4; x++ )
		play::tiling_set ( game, water, x, 0, 5 );

	world::world_write ( game, ground, game.types.tile_map_2d ) [ 57 ] = 1;

	world::entity ball = bodies_flat ( game, 0.0, 3.0, lathe::COLLIDER_2D_CIRCLE, true );
	world::entity sinker = bodies_flat ( game, 22.0, 3.0, lathe::COLLIDER_2D_CIRCLE, true );

	bodies_run ( bench, 150 );

	double ball_at [ 2 ] = { };
	double sinker_at [ 2 ] = { };

	stock::bytes_copy ( ball_at, world::world_read ( game, ball, game.types.position_2d ), 16 );
	stock::bytes_copy ( sinker_at, world::world_read ( game, sinker, game.types.position_2d ), 16 );

	stock::writer line;

	line.add ( "a ball dropped on a solid tile map rests on its top row, at " ).real ( ball_at [ 1 ] );
	report.expect ( stock::abs ( ball_at [ 1 ] - 0.5 ) < 0.02, line.get ( ) );
	report.expect ( sinker_at [ 1 ] < -5.0, "and one dropped on a map that is not solid falls through it" );

}

void tests::tiling_entity_menu_makes_2d_objects ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	const char* kinds [ 13 ] = { "box", "circle", "sprite", "tile_map", "light", "global_light", "camera", "spot_light", "area_light", "sun", "room", "flood_light", "grains" };
	world::entity made [ 13 ];
	bool fine = true;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	for ( int32_t k = 0; k < 13; k++ ) {

		int32_t steps = bench.doc.at;
		workshop::action_result one = workshop::actions_command ( registry, at, stock::writer ( ).add ( "entity_create_2d x=2 y=-3 kind=" ).add ( kinds [ k ] ).get ( ) );

		made [ k ] = one.fine ? world::scenes_find ( bench.game, workshop::actions_id ( one.value.get ( ) ) ) : world::entity ( );
		fine = fine && made [ k ].valid ( ) && bench.doc.at == steps + 1;

	}

	if ( !report.expect ( fine, "each 2D object is made as one step" ) )
		return;

	double place [ 3 ] = { };
	uint32_t shape = 9;
	uint32_t glow = 9;
	uint32_t sky = 9;
	uint32_t wide = 0;

	stock::bytes_copy ( place, world::world_read ( bench.game, made [ 0 ], bench.game.types.position ), 24 );
	stock::bytes_copy ( &shape, world::world_read ( bench.game, made [ 1 ], bench.game.types.shape_2d ), 4 );
	stock::bytes_copy ( &glow, world::world_read ( bench.game, made [ 4 ], bench.game.types.light_2d ), 4 );
	stock::bytes_copy ( &sky, world::world_read ( bench.game, made [ 5 ], bench.game.types.light_2d ), 4 );
	stock::bytes_copy ( &wide, world::world_read ( bench.game, made [ 3 ], bench.game.types.tile_map_2d ) + 48, 4 );

	report.expect ( place [ 0 ] == 2.0 && place [ 1 ] == -3.0 && world::world_has ( bench.game, made [ 0 ], bench.game.types.shape_2d ) && shape == 1, "where asked, a box and a circle as shapes" );
	report.expect ( world::world_has ( bench.game, made [ 2 ], bench.game.types.sprite_2d ) && wide == 16 && glow == TYPES_LIGHT_2D_POINT && sky == TYPES_LIGHT_2D_GLOBAL && world::world_has ( bench.game, made [ 6 ], bench.game.types.camera_2d ), "a sprite, a tile map sixteen tiles square, a point and a global light, and a camera" );

	report.expect ( world::world_has ( bench.game, made [ 12 ], bench.game.types.grains_2d ), "and a field of grains" );

	const uint32_t lamps [ 3 ] = { lathe::LIGHT_2D_SPOT, lathe::LIGHT_2D_AREA, lathe::LIGHT_2D_SUN };

	for ( int32_t k = 0; k < 3; k++ ) {

		uint32_t kind = 9;

		stock::bytes_copy ( &kind, world::world_read ( bench.game, made [ 7 + k ], bench.game.types.light_2d ), 4 );
		report.expect ( kind == lamps [ k ], stock::writer ( ).add ( kinds [ 7 + k ] ).add ( " makes that kind of 2D light" ).get ( ) );

	}

	stock::bytes_copy ( place, world::world_read ( bench.game, made [ 10 ], bench.game.types.position ), 24 );
	report.expect ( world::world_has ( bench.game, made [ 10 ], bench.game.types.room_2d ) && place [ 0 ] == 2.0 && place [ 1 ] == -3.0 && place [ 2 ] == -100.0, "and a room where asked, behind everything else" );
	report.expect ( world::world_has ( bench.game, made [ 11 ], bench.game.types.flood_2d ), "and a flood light" );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create_2d kind=sprite picture=art/hero.png" ).fine && !workshop::actions_command ( registry, at, "entity_create_2d kind=tree" ).fine, "a picture without an open project, or a kind it does not know, is refused" );

	const workshop::action_definition* maker = workshop::actions_find ( registry, "entity_create_2d" );

	report.expect ( maker && maker->menu == "Entity/2D object", "and it is in the Entity menu as 2D object" );

}

void tests::tiling_tests ( suite& into ) {

	into.add ( "tiling_types_match_the_sdk", tiling_types_match_the_sdk );
	into.add ( "tiling_cells_paint_and_read_back", tiling_cells_paint_and_read_back );
	into.add ( "tiling_cells_survive_a_scene_round_trip", tiling_cells_survive_a_scene_round_trip );
	into.add ( "tiling_draws_painted_cells_from_the_sheet", tiling_draws_painted_cells_from_the_sheet );
	into.add ( "tiling_draws_only_cells_in_view", tiling_draws_only_cells_in_view );
	into.add ( "tiling_finds_the_cell_under_a_point", tiling_finds_the_cell_under_a_point );
	into.add ( "tiling_actions_paint_and_fill_as_one_step_each", tiling_actions_paint_and_fill_as_one_step_each );
	into.add ( "tiling_actions_blend_with_a_rules_file", tiling_actions_blend_with_a_rules_file );
	into.add ( "tiling_brush_tools_switch_by_action", tiling_brush_tools_switch_by_action );
	into.add ( "tiling_brush_strokes_paint_the_scene_view", tiling_brush_strokes_paint_the_scene_view );
	into.add ( "tiling_solid_cells_merge_into_few_boxes", tiling_solid_cells_merge_into_few_boxes );
	into.add ( "tiling_solid_maps_hold_bodies_up", tiling_solid_maps_hold_bodies_up );
	into.add ( "tiling_entity_menu_makes_2d_objects", tiling_entity_menu_makes_2d_objects );

}