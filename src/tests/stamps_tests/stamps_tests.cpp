#include "tests/stamps_tests/stamps_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/tiling_tests/tiling_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/tiling/tiling.h"
#include "play/tilework/tilework.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/stamps/stamps.h"
#include "workshop/tiles/tiles.h"
#include "workshop/views/palette/palette.h"
#include "workshop/views/scene/scene.h"

tests::stamps_bench::~stamps_bench ( ) {

	play::tilework_close ( );
	animation::shelf_root ( stock::text ( ) );

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

bool tests::stamps_bench_start ( check& report, stamps_bench& bench, const char* rules ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-stamps", bench.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	bench.file = stock::path_join ( bench.root, stock::text ( "land.tiles" ) );
	os::file_replace ( bench.file, rules, stock::length ( rules ) );
	animation::shelf_root ( bench.root );
	os::folder_create ( stock::path_join ( bench.root, stock::text ( "project" ) ) );
	bench.game.file = stock::path_join ( bench.root, stock::text ( "project/test.project" ) );
	bench.game.folder = stock::path_parent ( bench.game.file );
	journal_bench_start ( bench.doc );
	workshop::actions_builtin ( bench.registry );
	bench.at.doc = &bench.doc.doc;
	bench.at.game = &bench.game;
	bench.at.brush = &bench.brush;
	bench.at.layout = &bench.layout;
	bench.at.handles = &bench.handles;

	uint64_t id = tiling_doc_map ( bench.doc );

	workshop::journal_set ( bench.doc.doc, id, "tile_map_2d.rules", "\"land.tiles\"" );
	bench.map = world::scenes_find ( bench.doc.game, id );
	bench.named = stock::writer ( ).add ( " id=@" ).natural ( id ).take ( );

	return true;

}

workshop::action_result tests::stamps_run ( stamps_bench& bench, const char* command ) {

	return workshop::actions_command ( bench.registry, bench.at, stock::writer ( ).add ( command ).add ( bench.named ).get ( ) );

}

uint32_t tests::stamps_cell ( const stamps_bench& bench, int32_t x, int32_t y ) {

	play::tiling_map map;

	play::tiling_read ( bench.doc.game, bench.map, map );

	return play::tiling_at ( map, x, y );

}

stock::text tests::stamps_file_text ( const stamps_bench& bench ) {

	stock::list < uint8_t > bytes;

	os::file_load ( bench.file, bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::stamps_lines_come_back_as_written ( check& report ) {

	const char* file = "lathe tiles 1\nstamp \"hut\" 3 2 1 2 3 5 0 7\nstamp \"a \\\"tall\\\" one\" 1 2 odd 4 8\n";
	play::tilework_rules rules;
	stock::lines_writer written;
	stock::text why;

	if ( !report.expect ( play::tilework_parse ( file, stock::length ( file ), rules, why ) && rules.stamps.count ( ) == 2, why.empty ( ) ? "two stamps are read" : why.get ( ) ) )
		return;

	const play::tilework_stamp& hut = rules.stamps [ 0 ];

	report.expect ( hut.cells [ 0 ] == 5 && hut.cells [ 1 ] == 0 && hut.cells [ 5 ] == 3 && !hut.odd && rules.stamps [ 1 ].odd, "the file's first row is the stamp's top one" );
	play::tilework_write ( rules, written );
	report.expect ( stock::equal ( written.out.get ( ), file ), written.out.get ( ) );

}

void tests::stamps_lines_say_what_is_wrong ( check& report ) {

	const char* form = "line 2: a stamp is its name, how many cells across and down, maybe odd, then its tiles row by row from the top, 0 for none";
	const char* wrong [ 6 ] [ 2 ] = {
		{ "lathe tiles 1\nstamp 3 2 1\n", form },
		{ "lathe tiles 1\nstamp \"\" 1 1 1\n", form },
		{ "lathe tiles 1\nstamp \"hut\" 2 2 1 2 3\n", form },
		{ "lathe tiles 1\nstamp \"hut\" 2 1 1 2 3\n", form },
		{ "lathe tiles 1\nstamp \"hut\" 65 1 1\n", form },
		{ "lathe tiles 1\nstamp \"hut\" 1 1 1\nstamp \"hut\" 1 1 2\n", "line 3: two stamps have the same name" }
	};

	for ( const auto& one : wrong ) {

		play::tilework_rules rules;
		stock::text why;
		bool fine = play::tilework_parse ( one [ 0 ], stock::length ( one [ 0 ] ), rules, why );

		report.expect ( !fine && why == one [ 1 ], why.get ( ) );

	}

}

void tests::stamps_are_taken_kept_placed_and_removed ( check& report ) {

	stamps_bench bench;
	const char* rules = "lathe tiles 1\n\ntile 3   open";

	if ( !stamps_bench_start ( report, bench, rules ) )
		return;

	report.expect ( !stamps_run ( bench, "stamp_keep name=hut" ).fine, "with an empty brush there is nothing to keep" );
	stamps_run ( bench, "tiles_paint x=1 y=1 tile=5" );
	stamps_run ( bench, "tiles_paint x=2 y=2 tile=6" );
	report.expect ( !stamps_run ( bench, "tiles_take x=4 y=0 width=2 height=2" ).fine, "a place with no tile is not taken" );
	report.expect ( !stamps_run ( bench, "tiles_take x=7 y=0 width=2 height=2" ).fine, "nor one that leaves the map" );

	workshop::action_result took = stamps_run ( bench, "tiles_take x=1 y=1 width=2 height=2" );

	report.expect ( took.fine && bench.brush.tool == BRUSHES_PAINT && bench.brush.stamp.cells.count ( ) == 4 && bench.brush.stamp.cells [ 0 ] == 5 && bench.brush.stamp.cells [ 3 ] == 6, took.message.get ( ) );
	report.expect ( !stamps_run ( bench, "stamp_keep name=\"\"" ).fine, "a stamp needs a name" );

	workshop::action_result kept = stamps_run ( bench, "stamp_keep name=hut" );
	stock::text wrote = stamps_file_text ( bench );

	report.expect ( kept.fine && wrote == "lathe tiles 1\n\ntile 3   open\nstamp \"hut\" 2 2 0 6 5 0\n", wrote.get ( ) );
	report.expect ( !stamps_run ( bench, "stamp_keep name=hut" ).fine, "a name is kept once" );
	stamps_run ( bench, "tiles_pick tile=2" );
	report.expect ( bench.brush.stamp.cells.empty ( ), "picking a tile puts the stamp down" );
	report.expect ( stamps_run ( bench, "stamp_use name=hut" ).fine && bench.brush.stamp.name == "hut" && bench.brush.stamp.cells.count ( ) == 4, "and it is taken up again by its name" );
	report.expect ( !stamps_run ( bench, "stamp_use name=shed" ).fine, "a name that is not there is refused" );

	int32_t steps = bench.doc.doc.at;

	stamps_run ( bench, "tiles_paint x=5 y=0 tile=1" );
	report.expect ( stamps_run ( bench, "stamp_place name=hut x=4 y=0" ).fine && stamps_cell ( bench, 4, 0 ) == 5 && stamps_cell ( bench, 5, 1 ) == 6 && stamps_cell ( bench, 5, 0 ) == 1 && stamps_cell ( bench, 4, 1 ) == 0, "placing it lays its tiles, and its empty cells leave what is there" );
	report.expect ( bench.doc.doc.at == steps + 2, "as one step" );
	report.expect ( stamps_run ( bench, "stamp_place name=hut x=7 y=3" ).fine && stamps_cell ( bench, 7, 3 ) == 5, "over the edge, the part on the map is laid" );
	report.expect ( !stamps_run ( bench, "stamp_place name=hut x=40 y=40" ).fine && bench.doc.doc.at == steps + 3, "off the map nothing is, and there is no step" );

	workshop::action_result dropped = stamps_run ( bench, "stamp_drop name=hut" );

	wrote = stamps_file_text ( bench );
	report.expect ( dropped.fine && wrote == "lathe tiles 1\n\ntile 3   open\n", wrote.get ( ) );
	report.expect ( stamps_cell ( bench, 4, 0 ) == 5, "what it laid stays" );

}

void tests::stamps_come_from_the_sheet ( check& report ) {

	stamps_bench bench;

	if ( !stamps_bench_start ( report, bench, "lathe tiles 1\n" ) )
		return;

	workshop::action_result picked = stamps_run ( bench, "tiles_pick tile=2 across=2 down=2" );
	const play::tilework_stamp& stamp = bench.brush.stamp;

	report.expect ( picked.fine && stamp.cells.count ( ) == 4 && stamp.cells [ 0 ] == 6 && stamp.cells [ 1 ] == 7 && stamp.cells [ 2 ] == 2 && stamp.cells [ 3 ] == 3, picked.message.get ( ) );
	report.expect ( !stamps_run ( bench, "tiles_pick tile=4 across=2" ).fine && !stamps_run ( bench, "tiles_pick tile=5 down=2" ).fine, "a rectangle that leaves the sheet is refused" );

}

void tests::stamps_scatter_by_chance_and_stay_put ( check& report ) {

	workshop::tile_brush brush;
	const uint32_t cells [ 4 ] = { 3, 0, 5, 7 };
	int32_t counts [ 9 ] = { };

	brush.stamp.width = 2;
	brush.stamp.height = 2;

	for ( uint32_t cell : cells )
		brush.stamp.cells.push ( cell );

	brush.scatter = true;

	workshop::tile_source source = workshop::stamps_source ( brush );
	bool same = true;

	for ( int32_t i = 0; i < STAMPS_TEST_CELLS; i++ ) {

		uint32_t value = workshop::stamps_value ( source, i % 64, i / 64 );

		same = same && value == workshop::stamps_value ( source, i % 64, i / 64 );
		counts [ value ]++;

	}

	int32_t least = STAMPS_TEST_CELLS / 3 * 9 / 10;

	report.expect ( same, "a cell gets the same tile each time it is passed" );
	report.expect ( counts [ 0 ] == 0 && counts [ 3 ] > least && counts [ 5 ] > least && counts [ 7 ] > least, stock::writer ( ).add ( "each tile of the stamp comes up about as often: " ).number ( counts [ 3 ] ).add ( ", " ).number ( counts [ 5 ] ).add ( ", " ).number ( counts [ 7 ] ).get ( ) );

}

void tests::stamps_fill_as_a_pattern ( check& report ) {

	stamps_bench bench;

	if ( !stamps_bench_start ( report, bench, "lathe tiles 1\n" ) )
		return;

	stamps_run ( bench, "tiles_paint x=3 y=0 height=4 tile=8" );
	stamps_run ( bench, "tiles_pick tile=1 across=2 down=1" );

	workshop::tile_source source = workshop::stamps_source ( bench.brush );

	source.from_x = 1;

	int32_t count = workshop::tiles_flood ( bench.doc.game, bench.map, 1, 1, source );
	bool fine = count == 12;

	for ( int32_t y = 0; y < 4; y++ )
		fine = fine && stamps_cell ( bench, 0, y ) == 2 && stamps_cell ( bench, 1, y ) == 1 && stamps_cell ( bench, 2, y ) == 2 && stamps_cell ( bench, 3, y ) == 8 && stamps_cell ( bench, 4, y ) == 0;

	report.expect ( fine, "a fill lays the stamp over and over from the cell clicked, and stops where other tiles stand" );

}

void tests::stamps_keep_their_rows_on_hexagons ( check& report ) {

	stamps_bench bench;

	if ( !stamps_bench_start ( report, bench, "lathe tiles 1\n" ) )
		return;

	uint8_t* cell = world::world_write ( bench.doc.game, bench.map, bench.doc.game.types.tile_map_2d );
	play::tiling_map map;

	reinterpret_cast < lathe::tile_map_2d* > ( cell )->grid = lathe::GRID_2D_HEX_ROWS;
	stamps_run ( bench, "tiles_paint x=0 y=1 tile=4" );
	stamps_run ( bench, "tiles_take x=0 y=1" );
	play::tiling_read ( bench.doc.game, bench.map, map );

	int32_t x = 5;
	int32_t even = 2;
	int32_t odd = 3;

	workshop::stamps_corner ( map, bench.brush.stamp, x, even );
	workshop::stamps_corner ( map, bench.brush.stamp, x, odd );
	report.expect ( bench.brush.stamp.odd && x == 5 && even == 1 && odd == 3, "a stamp from an odd row is laid on odd rows, so that its cells keep their places beside each other" );

}

void tests::stamps_drag_in_the_scene_view ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	play::tiling_map map;

	shell_bench_start ( bench );

	uint64_t id = tiling_doc_map ( bench );
	world::entity one = world::scenes_find ( bench.game, id );

	play::tiling_set ( bench.game, one, 0, 0, 1 );
	play::tiling_set ( bench.game, one, 1, 0, 2 );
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

	float sx [ 8 ] = { };
	float sy [ 8 ] = { };

	for ( int32_t i = 0; i < 8; i++ )
		workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, i + 0.5, i < 2 ? 0.5 : 2.5, sx [ i ], sy [ i ] );

	int32_t steps = bench.doc.at;

	workshop::shell_act ( made, "tiles_taker" );
	shell_pointer ( made, sx [ 1 ], sy [ 1 ], false, false, 0.0f );
	shell_pointer ( made, sx [ 1 ], sy [ 1 ], true, false, 0.0f );
	shell_pointer ( made, sx [ 0 ], sy [ 0 ], true, false, 0.0f );
	shell_pointer ( made, sx [ 0 ], sy [ 0 ], false, false, 0.0f );

	const workshop::tile_brush& brush = made.scene.brush;

	report.expect ( brush.stamp.width == 2 && brush.stamp.height == 1 && brush.stamp.cells [ 0 ] == 1 && brush.stamp.cells [ 1 ] == 2 && brush.tool == BRUSHES_PAINT && bench.doc.at == steps, "a drag with the take tool, either way, takes the cells into the brush and changes nothing" );
	shell_pointer ( made, sx [ 2 ], sy [ 2 ], true, false, 0.0f );
	shell_pointer ( made, sx [ 5 ], sy [ 5 ], true, false, 0.0f );
	shell_pointer ( made, sx [ 5 ], sy [ 5 ], false, false, 0.0f );
	play::tiling_read ( bench.game, one, map );
	report.expect ( play::tiling_at ( map, 2, 2 ) == 1 && play::tiling_at ( map, 3, 2 ) == 2 && play::tiling_at ( map, 4, 2 ) == 1 && play::tiling_at ( map, 5, 2 ) == 2 && play::tiling_at ( map, 6, 2 ) == 0 && bench.doc.at == steps + 1, "a drag with the stamp repeats it side by side, as one step" );

	workshop::palette_layout layout = workshop::views_palette_layout ( made, map, view.x, view.y, view.width, view.height );
	float px [ 2 ] = { };
	float py [ 2 ] = { };

	workshop::views_palette_swatch ( layout, 1, px [ 0 ], py [ 0 ] );
	workshop::views_palette_swatch ( layout, 6, px [ 1 ], py [ 1 ] );
	shell_pointer ( made, px [ 0 ] + 4.0f, py [ 0 ] + 4.0f, true, false, 0.0f );
	shell_pointer ( made, px [ 1 ] + 4.0f, py [ 1 ] + 4.0f, true, false, 0.0f );
	shell_pointer ( made, px [ 1 ] + 4.0f, py [ 1 ] + 4.0f, false, false, 0.0f );
	report.expect ( brush.stamp.width == 2 && brush.stamp.height == 2 && brush.stamp.cells [ 2 ] == 2 && brush.stamp.cells [ 1 ] == 7 && bench.doc.at == steps + 1, "a drag over the palette takes those tiles of the sheet" );

}

void tests::stamps_tests ( suite& into ) {

	into.add ( "stamps_lines_come_back_as_written", stamps_lines_come_back_as_written );
	into.add ( "stamps_lines_say_what_is_wrong", stamps_lines_say_what_is_wrong );
	into.add ( "stamps_are_taken_kept_placed_and_removed", stamps_are_taken_kept_placed_and_removed );
	into.add ( "stamps_come_from_the_sheet", stamps_come_from_the_sheet );
	into.add ( "stamps_scatter_by_chance_and_stay_put", stamps_scatter_by_chance_and_stay_put );
	into.add ( "stamps_fill_as_a_pattern", stamps_fill_as_a_pattern );
	into.add ( "stamps_keep_their_rows_on_hexagons", stamps_keep_their_rows_on_hexagons );
	into.add ( "stamps_drag_in_the_scene_view", stamps_drag_in_the_scene_view );

}