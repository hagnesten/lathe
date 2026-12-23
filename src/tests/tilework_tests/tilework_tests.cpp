#include "tests/tilework_tests/tilework_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/bodies/bodies.h"
#include "play/laying/laying.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "content/kinds/kinds.h"
#include "workshop/targeting/targeting.h"
#include "workshop/views/palette/palette.h"
#include "world/events/events.h"
#include "world/resources/resources.h"
#include "world/store/store.h"

tests::tilework_bench::~tilework_bench ( ) {

	play::tilework_close ( );
	animation::shelf_root ( stock::text ( ) );

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

bool tests::tilework_bench_start ( check& report, tilework_bench& bench, const char* rules, uint32_t grid, uint32_t width, uint32_t height ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-tiles", bench.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	os::file_replace ( stock::path_join ( bench.root, stock::text ( "land.tiles" ) ), rules, stock::length ( rules ) );
	animation::shelf_root ( bench.root );
	world::world_start ( bench.game );
	bench.map = world::world_create ( bench.game );
	world::world_add ( bench.game, bench.map, bench.game.types.position );
	world::world_add ( bench.game, bench.map, bench.game.types.tile_map_2d );

	lathe::tile_map_2d made;

	made.width = width;
	made.height = height;
	made.columns = 8;
	made.rows = 8;
	made.grid = grid;
	made.solid = true;
	tilework_map_set ( bench, made );

	const play::tilework_file* read = play::tilework_find ( "land.tiles" );

	return report.expect ( read->problem.empty ( ), read->problem.empty ( ) ? "the rules are read" : read->problem.get ( ) );

}

void tests::tilework_map_set ( tilework_bench& bench, const lathe::tile_map_2d& made ) {

	uint8_t* cell = world::world_write ( bench.game, bench.map, bench.game.types.tile_map_2d );
	world::store_handle picture;
	world::store_handle rules;

	stock::bytes_copy ( cell, &made, sizeof ( made ) );
	world::store_text_set ( bench.game.data, picture, "land.png" );
	world::store_text_set ( bench.game.data, rules, "land.tiles" );
	stock::bytes_copy ( cell, &picture, 8 );
	stock::bytes_copy ( cell + 64, &rules, 8 );

}

bool tests::tilework_row_is ( const tilework_bench& bench, int32_t y, const uint32_t* wanted, int32_t count ) {

	play::tiling_map map;

	play::tiling_read ( bench.game, bench.map, map );

	for ( int32_t x = 0; x < count; x++ )
		if ( play::tiling_at ( map, x, y ) != wanted [ x ] )
			return false;

	return true;

}

float tests::tilework_fall ( tilework_bench& bench, float x, float from ) {

	const float start [ 3 ] = { x, from, 0.0f };
	const float down [ 3 ] = { 0.0f, -1.0f, 0.0f };
	lathe::hit found;

	return play::bodies_ray ( bench.game, true, start, down, 100.0f, 0xFFFFFFFFu, world::entity ( ), found ) ? found.point.y : -100.0f;

}

bool tests::tilework_within ( const stock::vector2* corners, int32_t count, double x, double y ) {

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector2 a = corners [ i ];
		stock::vector2 b = corners [ ( i + 1 ) % count ];

		if ( ( b.x - a.x ) * ( y - a.y ) - ( b.y - a.y ) * ( x - a.x ) < 0.0 )
			return false;

	}

	return true;

}

void tests::tilework_files_say_what_is_wrong ( check& report ) {

	const char* wrong [ 11 ] [ 2 ] = {
		{ "", "it is empty" },
		{ "lathe grains 1\n", "it does not start with lathe tiles 1" },
		{ "lathe tiles 1\nrule 3\n", "line 2: a line starts with tile, run, blend, fit, join or stamp" },
		{ "lathe tiles 1\ntile 0 open\n", "line 2: a tile is a whole number from 1" },
		{ "lathe tiles 1\ntile 3 shape 0 0 1 0\n", "line 2: a tile is open, or has a shape of 3 to 8 corners, each an x and a y from 0 to 1" },
		{ "lathe tiles 1\ntile 3 shape 0 0 1 0 0.2 0.2 0 1\n", "line 2: a shape's corners go around it once, bending the same way at each" },
		{ "lathe tiles 1\nrun 5 4 rate 2\n", "line 2: a run is its first and last tile and a rate above 0 and up to 1000, as run 5 8 rate 6" },
		{ "lathe tiles 1\nfit 5 \"111\" \"1.1\" \"111\"\n", "line 2: a fit belongs to the blend above it" },
		{ "lathe tiles 1\nblend \"sand\"\nfit 5 \"1x1\" \"1.1\" \"111\"\n", "line 3: around a fit, 1 is the same blend, 0 is anything else and . is either" },
		{ "lathe tiles 1\nblend \"sand\"\nfit 5 \"111\" \"1.1\" \"111\"\nblend \"mud\"\nfit 5 \"...\" \"...\" \"...\"\n", "line 5: a tile belongs to one blend, by its fits or by a join" },
		{ "lathe tiles 1\nrun 5 8 rate 1e300\n", "line 2: a run is its first and last tile and a rate above 0 and up to 1000, as run 5 8 rate 6" }
	};

	for ( const auto& one : wrong ) {

		play::tilework_rules rules;
		stock::text why;
		bool fine = play::tilework_parse ( one [ 0 ], stock::length ( one [ 0 ] ), rules, why );

		report.expect ( !fine && why == one [ 1 ], why.get ( ) );

	}

	play::tilework_form star;
	const stock::vector2 points [ 5 ] = { { 0.5f, 1.0f }, { 0.2f, 0.0f }, { 1.0f, 0.65f }, { 0.0f, 0.65f }, { 0.8f, 0.0f } };

	star.count = 5;
	stock::bytes_copy ( star.corners, points, sizeof ( points ) );
	report.expect ( !play::tilework_convex ( star ), "a star, which bends the same way at each corner but goes around twice, is refused too" );

}

void tests::tilework_palette_names_a_broken_file ( check& report ) {

	tilework_bench bench;
	play::tiling_map map;
	const char* broken = "lathe tiles 1\nblend \"grass\"\nfit 5 \"111\"\n";
	const char* mended = "lathe tiles 1\nblend \"grass\"\nfit 5 \"111\" \"1.1\" \"111\"\n";

	if ( !tilework_bench_start ( report, bench, mended, lathe::GRID_2D_SQUARE, 4, 4 ) )
		return;

	stock::text full = stock::path_join ( bench.root, stock::text ( "land.tiles" ) );

	play::tiling_read ( bench.game, bench.map, map );
	report.expect ( workshop::views_palette_problem ( map ).empty ( ), "a file that reads has nothing to say" );
	os::file_replace ( full, broken, stock::length ( broken ) );
	play::tilework_forget ( animation::shelf_full ( "land.tiles" ) );

	stock::text said = workshop::views_palette_problem ( map );

	report.expect ( said == "land.tiles is not used: line 3: a fit is a tile, the cells above, beside and below it, and maybe a weight from 1", said.get ( ) );
	os::file_replace ( full, mended, stock::length ( mended ) );
	play::tilework_forget ( animation::shelf_full ( "land.tiles" ) );
	report.expect ( workshop::views_palette_problem ( map ).empty ( ), "and mended, it is used again" );
	map.rules = "";
	report.expect ( workshop::views_palette_problem ( map ).empty ( ), "a map with no rules has no problem" );

}

void tests::tilework_every_asset_kind_has_a_name ( check& report ) {

	for ( int32_t i = 0; i <= TYPES_ASSET_SHADE; i++ )
		report.expect ( workshop::targeting_asset_name ( i ) != nullptr, stock::writer ( ).add ( "asset kind " ).number ( i ).add ( " has a name to pick by" ).get ( ) );

	report.expect ( stock::equal ( workshop::targeting_asset_name ( TYPES_ASSET_TILES ), "tile rules file" ) && stock::equal ( workshop::targeting_asset_name ( TYPES_ASSET_SHADE ), "picture or light profile" ), "tile rules and light shades keep theirs apart" );
	report.expect ( content::kinds_of ( "land/ground.tiles" ) == content::asset_kind::TILES && static_cast < int32_t > ( content::asset_kind::TILES ) == TYPES_ASSET_TILES, "a .tiles file is what the field asks for" );

}

void tests::tilework_files_come_back_as_written ( check& report ) {

	const char* file =
		"lathe tiles 1\n"
		"tile 3 open\n"
		"tile 4 shape 0.0 0.0 1.0 0.0 1.0 0.5\n"
		"run 9 12 rate 7.5\n"
		"blend \"grass\" edge\n"
		"fit 1 \"111\" \"1.1\" \"111\"\n"
		"fit 2 \"111\" \"1.1\" \"111\" weight 3\n"
		"join 4 14\n"
		"blend \"path\"\n"
		"fit 6 \".1.\" \"...\" \".0.\"\n";
	play::tilework_rules rules;
	stock::lines_writer written;
	stock::text why;

	if ( !report.expect ( play::tilework_parse ( file, stock::length ( file ), rules, why ), why.empty ( ) ? "a file with one of everything is read" : why.get ( ) ) )
		return;

	play::tilework_write ( rules, written );
	report.expect ( stock::equal ( written.out.get ( ), file ), written.out.get ( ) );

	const char* clockwise = "lathe tiles 1\ntile 4 shape 0 0 0.5 1 1 0\n";

	play::tilework_parse ( clockwise, stock::length ( clockwise ), rules, why );
	report.expect ( rules.forms.count ( ) == 1 && rules.forms [ 0 ].corners [ 0 ].x == 1.0f && rules.forms [ 0 ].corners [ 1 ].y == 1.0f && rules.forms [ 0 ].corners [ 2 ].x == 0.0f, "corners given clockwise are kept the other way around" );

}

void tests::tilework_blends_fit_their_neighbors ( check& report ) {

	tilework_bench bench;
	const char* rules =
		"lathe tiles 1\n"
		"blend \"grass\"\n"
		"fit 5 \".1.\" \"1.1\" \".1.\"\n"
		"fit 1 \".0.\" \"0.1\" \".1.\"\n"
		"fit 2 \".0.\" \"1.1\" \".1.\"\n"
		"fit 3 \".0.\" \"1.0\" \".1.\"\n"
		"fit 4 \".1.\" \"0.1\" \".1.\"\n"
		"fit 6 \".1.\" \"1.0\" \".1.\"\n"
		"fit 7 \".1.\" \"0.1\" \".0.\"\n"
		"fit 8 \".1.\" \"1.1\" \".0.\"\n"
		"fit 9 \".1.\" \"1.0\" \".0.\"\n"
		"fit 10 \"...\" \"...\" \"...\"\n"
		"join 20\n";
	const uint32_t rows [ 5 ] [ 5 ] = { { 0, 0, 0, 0, 0 }, { 0, 7, 8, 9, 0 }, { 0, 4, 5, 6, 0 }, { 0, 1, 2, 3, 0 }, { 0, 0, 0, 0, 0 } };
	bool fine = true;

	if ( !tilework_bench_start ( report, bench, rules, lathe::GRID_2D_SQUARE, 5, 5 ) )
		return;

	play::tiling_lay ( bench.game, bench.map, 1, 1, 3, 3, 10 );

	for ( int32_t y = 0; y < 5; y++ )
		fine = fine && tilework_row_is ( bench, y, rows [ y ], 5 );

	report.expect ( fine, "a square of grass three cells wide gets its corners, sides and middle" );
	play::tiling_lay ( bench.game, bench.map, 3, 1, 1, 1, 0 );

	const uint32_t low [ 5 ] = { 0, 7, 9, 0, 0 };
	const uint32_t middle [ 5 ] = { 0, 4, 5, 9, 0 };

	report.expect ( tilework_row_is ( bench, 1, low, 5 ) && tilework_row_is ( bench, 2, middle, 5 ), "with a corner taken out the cells beside it change to fit" );
	play::tiling_lay ( bench.game, bench.map, 3, 1, 1, 1, 20 );

	const uint32_t joined [ 5 ] = { 0, 7, 8, 20, 0 };

	report.expect ( tilework_row_is ( bench, 1, joined, 5 ), "a tile that joins the blend stays as painted, and its neighbors fit it" );
	play::tiling_lay ( bench.game, bench.map, -3, 4, 4, 9, 10 );

	const uint32_t top [ 5 ] = { 10, 0, 0, 0, 0 };

	report.expect ( tilework_row_is ( bench, 4, top, 5 ), "cells outside the map are left out, and one that nothing else fits takes the last tile" );

}

void tests::tilework_blends_fit_hexagons ( check& report ) {

	const char* rules [ 2 ] = {
		"lathe tiles 1\n"
		"blend \"water\"\n"
		"fit 1 \"11\" \"11\" \"11\"\n"
		"fit 2 \"00\" \"00\" \"10\"\n"
		"fit 3 \"00\" \"00\" \"01\"\n"
		"fit 4 \"..\" \"..\" \"..\"\n",
		"lathe tiles 1\n"
		"blend \"water\"\n"
		"fit 1 \"111\" \"\" \"111\"\n"
		"fit 2 \"000\" \"\" \"100\"\n"
		"fit 3 \"000\" \"\" \"001\"\n"
		"fit 4 \"...\" \"\" \"...\"\n"
	};
	const int32_t rings [ 2 ] [ 7 ] [ 2 ] = {
		{ { 2, 2 }, { 1, 3 }, { 2, 3 }, { 1, 2 }, { 3, 2 }, { 1, 1 }, { 2, 1 } },
		{ { 2, 2 }, { 1, 2 }, { 2, 3 }, { 3, 2 }, { 1, 1 }, { 2, 1 }, { 3, 1 } }
	};
	const int32_t tops [ 2 ] [ 2 ] = { { 1, 3 }, { 1, 2 } };

	for ( int32_t g = 0; g < 2; g++ ) {

		tilework_bench bench;
		play::tiling_map map;
		bool others = true;

		if ( !tilework_bench_start ( report, bench, rules [ g ], g == 0 ? lathe::GRID_2D_HEX_ROWS : lathe::GRID_2D_HEX_COLUMNS, 6, 6 ) )
			return;

		for ( const int32_t* cell : rings [ g ] )
			play::tiling_lay ( bench.game, bench.map, cell [ 0 ], cell [ 1 ], 1, 1, 4 );

		play::tiling_read ( bench.game, bench.map, map );

		for ( int32_t i = 1; i < 7; i++ )
			others = others && play::tiling_at ( map, rings [ g ] [ i ] [ 0 ], rings [ g ] [ i ] [ 1 ] ) == 4;

		report.expect ( play::tiling_at ( map, 2, 2 ) == 1 && others, g == 0 ? "in rows of hexagons a cell with all six around it is the middle" : "and in columns of hexagons" );
		play::tiling_lay ( bench.game, bench.map, 0, 0, 6, 6, 0 );
		play::tiling_lay ( bench.game, bench.map, 2, 2, 1, 1, 4 );
		play::tiling_lay ( bench.game, bench.map, tops [ g ] [ 0 ], tops [ g ] [ 1 ], 1, 1, 4 );
		play::tiling_read ( bench.game, bench.map, map );
		report.expect ( play::tiling_at ( map, tops [ g ] [ 0 ], tops [ g ] [ 1 ] ) == 3 && play::tiling_at ( map, 2, 2 ) == 4, "a cell up and to the left has its neighbor down and to the right" );

	}

}

void tests::tilework_weights_share_out_the_same_places ( check& report ) {

	tilework_bench bench;
	const char* rules = "lathe tiles 1\nblend \"grass\" edge\nfit 1 \"111\" \"1.1\" \"111\"\nfit 2 \"111\" \"1.1\" \"111\" weight 3\n";
	play::tiling_map map;
	int32_t counts [ 3 ] = { };

	if ( !tilework_bench_start ( report, bench, rules, lathe::GRID_2D_SQUARE, 100, 100 ) )
		return;

	play::tiling_lay ( bench.game, bench.map, 0, 0, 100, 100, 1 );
	play::tiling_read ( bench.game, bench.map, map );

	for ( int32_t i = 0; i < 10000; i++ )
		counts [ play::tiling_at ( map, i % 100, i / 100 ) ]++;

	stock::writer said;

	said.add ( "with weights 1 and 3 about a quarter of 10000 cells take the first tile, " ).number ( counts [ 1 ] ).add ( ", and the rest the second, " ).number ( counts [ 2 ] );
	report.expect ( counts [ 0 ] == 0 && counts [ 1 ] > 2300 && counts [ 1 ] < 2700, said.get ( ) );

	uint32_t held = play::tiling_at ( map, 57, 31 );

	play::tiling_lay ( bench.game, bench.map, 57, 31, 1, 1, 0 );
	play::tiling_lay ( bench.game, bench.map, 57, 31, 1, 1, 3 - held );
	play::tiling_read ( bench.game, bench.map, map );
	report.expect ( play::tiling_at ( map, 57, 31 ) == held, "a cell painted again, with either tile, takes the one its place gives it" );

}

void tests::tilework_runs_show_their_frames ( check& report ) {

	const char* file = "lathe tiles 1\nrun 9 11 rate 4\n";
	play::tilework_rules rules;
	stock::text why;

	play::tilework_parse ( file, stock::length ( file ), rules, why );
	report.expect ( play::tilework_shown ( rules, 9, 0.0 ) == 9 && play::tilework_shown ( rules, 9, 0.24 ) == 9 && play::tilework_shown ( rules, 9, 0.25 ) == 10 && play::tilework_shown ( rules, 9, 0.5 ) == 11 && play::tilework_shown ( rules, 9, 0.75 ) == 9, "at 4 a second a run of three tiles changes every quarter second and starts over" );
	report.expect ( play::tilework_shown ( rules, 10, 0.25 ) == 10 && play::tilework_shown ( rules, 40, 0.25 ) == 40, "the tiles inside the run, painted themselves, and tiles past every rule stand still" );

	tilework_bench bench;
	stock::list < code::module_picture > drawn;
	play::drawing_frame frame;
	const double ticked [ 2 ] = { 0.25, 0.0 };
	const int64_t number = 4;

	if ( !tilework_bench_start ( report, bench, file, lathe::GRID_2D_SQUARE, 1, 1 ) )
		return;

	uint8_t* tick = world::resource_add ( bench.game, bench.game.types.tick );

	stock::bytes_copy ( tick, ticked, 16 );
	stock::bytes_copy ( tick + 8, &number, 8 );
	play::tiling_lay ( bench.game, bench.map, 0, 0, 1, 1, 9 );
	frame.scale = 10.0f;
	frame.width = 100.0f;
	frame.height = 100.0f;
	play::tiling_pictures ( bench.game, bench.map, play::drawing_place ( bench.game, bench.map ), frame, drawn );
	report.expect ( drawn.count ( ) == 1 && drawn [ 0 ].window [ 0 ] == 0.125f && drawn [ 0 ].window [ 1 ] == 0.125f, "four ticks of a quarter second in, the map draws the run's second tile" );

}

bool tests::tilework_diamond_covers ( const graphics::sprite_instance& one, float x, float y ) {

	const float sheet [ 2 ] = { TILEWORK_TEST_SHEET, TILEWORK_TEST_ART };
	const float at [ 2 ] = { x, y };
	float texel [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		float along = ( at [ i ] - one.center [ i ] ) / one.size [ i ] + 0.5f;

		if ( along < 0.0f || along >= 1.0f )
			return false;

		float low = static_cast < float > ( one.uv_low [ i ] ) / 65535.0f;
		float high = static_cast < float > ( one.uv_high [ i ] ) / 65535.0f;

		texel [ i ] = stock::floor ( ( low + ( high - low ) * along ) * sheet [ i ] );

	}

	float across = texel [ 0 ] - stock::floor ( texel [ 0 ] / TILEWORK_TEST_ART ) * TILEWORK_TEST_ART;

	return stock::abs ( across - 31.5f ) / 32.0f + stock::abs ( texel [ 1 ] - 47.5f ) / 16.0f < 1.0f;

}

void tests::tilework_diamonds_leave_no_pixel_between_them ( check& report ) {

	tilework_bench bench;
	lathe::tile_map_2d made;
	int32_t missed = 0;
	int32_t seen = 0;

	if ( !tilework_bench_start ( report, bench, "lathe tiles 1\n", lathe::GRID_2D_DIAMOND, 9, 9 ) )
		return;

	made.width = 9;
	made.height = 9;
	made.grid = lathe::GRID_2D_DIAMOND;
	made.cell = { 2.0f, 1.0f };
	made.art = { 2.0f, 2.0f };
	made.columns = 4;
	made.rows = 1;
	tilework_map_set ( bench, made );

	for ( int32_t i = 0; i < 81; i++ )
		play::tiling_lay ( bench.game, bench.map, i % 9, i / 9, 1, 1, static_cast < uint32_t > ( i % 4 + 1 ) );

	for ( int32_t step = 0; step < TILEWORK_TEST_ZOOMS; step++ ) {

		stock::list < code::module_picture > drawn;
		stock::list < graphics::sprite_instance > placed;
		play::drawing_frame frame;

		frame.scale = 24.0f + static_cast < float > ( step ) * 0.71f;
		frame.width = TILEWORK_TEST_VIEW;
		frame.height = TILEWORK_TEST_VIEW;
		frame.x = 0.3 * step / TILEWORK_TEST_ZOOMS;
		frame.y = 4.5;
		play::tiling_pictures ( bench.game, bench.map, play::drawing_place ( bench.game, bench.map ), frame, drawn );

		for ( const code::module_picture& one : drawn ) {

			graphics::sprite made_of;
			graphics::sprite_instance instance;

			for ( int32_t i = 0; i < 2; i++ ) {

				made_of.position [ i ] = one.center [ i ];
				made_of.size [ i ] = one.size [ i ];
				made_of.source [ i ] = one.window [ i ] * ( i ? TILEWORK_TEST_ART : TILEWORK_TEST_SHEET );
				made_of.source [ i + 2 ] = one.window [ i + 2 ] * ( i ? TILEWORK_TEST_ART : TILEWORK_TEST_SHEET );

			}

			graphics::sprite_instance_fill ( made_of, static_cast < int32_t > ( TILEWORK_TEST_SHEET ), static_cast < int32_t > ( TILEWORK_TEST_ART ), true, instance );
			placed.push ( instance );

		}

		for ( float y = 0.5f; y < TILEWORK_TEST_VIEW; y += 1.0f ) {

			for ( float x = 0.5f; x < TILEWORK_TEST_VIEW; x += 1.0f ) {

				bool covered = false;

				for ( int32_t i = 0; i < placed.count ( ) && !covered; i++ )
					covered = tilework_diamond_covers ( placed [ i ], x, y );

				missed += covered ? 0 : 1;
				seen++;

			}

		}

	}

	report.expect ( missed == 0, stock::writer ( ).add ( "no pixel falls between two diamonds at any zoom: " ).number ( missed ).add ( " of " ).number ( seen ).take ( ).get ( ) );

}

void tests::tilework_grids_give_each_point_one_cell ( check& report ) {

	const char* names [ TILEWORK_TEST_GRIDS ] = { "squares", "diamonds", "rows of hexagons", "columns of hexagons" };

	for ( uint32_t grid = 0; grid < TILEWORK_TEST_GRIDS; grid++ ) {

		play::tiling_map map;
		play::tiling_solid whole;
		world::placed_transform placed;
		stock::random_state dice = stock::random_seeded ( 7 + grid );
		stock::vector2 corners [ TILEWORK_CORNERS_MOST ];
		int32_t wrong = 0;
		int32_t inside = 0;

		map.grid = grid;
		map.width = 9;
		map.height = 7;
		map.cell [ 0 ] = 2.0f;
		map.cell [ 1 ] = 1.0f;
		placed.position = { 3.0, -2.0, 0.0 };
		placed.scale = { 1.5f, 0.5f, 1.0f };

		int32_t count = play::tiling_outline ( map, 1, 1, corners );

		play::tiling_bounds ( map, whole );

		for ( int32_t i = 0; i < 2000; i++ ) {

			double lx = whole.x + stock::random_between ( dice, -15.0f, 15.0f );
			double ly = whole.y + stock::random_between ( dice, -7.0f, 7.0f );
			double wx = 0.0;
			double wy = 0.0;
			int32_t x = -1;
			int32_t y = -1;
			int32_t holders = 0;
			int32_t held_x = -1;
			int32_t held_y = -1;

			for ( int32_t cell = 0; cell < 63; cell++ ) {

				double mx = 0.0;
				double my = 0.0;

				play::tiling_middle ( map, cell % 9, cell / 9, mx, my );

				if ( !tilework_within ( corners, count, lx - mx, ly - my ) )
					continue;

				holders++;
				held_x = cell % 9;
				held_y = cell / 9;

			}

			play::tiling_place ( placed, lx, ly, wx, wy );

			bool found = play::tiling_cell_of ( map, placed, wx, wy, x, y );

			inside += holders;
			wrong += found != ( holders == 1 ) || ( found && ( x != held_x || y != held_y ) ) ? 1 : 0;

		}

		stock::writer said;

		said.add ( "of 2000 points over " ).add ( names [ grid ] ).add ( ", the " ).number ( inside ).add ( " inside the map are each in the one cell whose outline holds them; wrong: " ).number ( wrong );
		report.expect ( wrong == 0 && inside > 200, said.get ( ) );

	}

}

void tests::tilework_diamonds_draw_back_to_front ( check& report ) {

	tilework_bench bench;
	stock::list < code::module_picture > drawn;
	play::drawing_frame frame;
	lathe::tile_map_2d made;
	bool ordered = true;

	if ( !tilework_bench_start ( report, bench, "lathe tiles 1\n", lathe::GRID_2D_DIAMOND, 3, 3 ) )
		return;

	made.width = 3;
	made.height = 3;
	made.grid = lathe::GRID_2D_DIAMOND;
	made.cell = { 2.0f, 1.0f };
	made.art = { 2.0f, 3.0f };
	tilework_map_set ( bench, made );
	play::tiling_lay ( bench.game, bench.map, 0, 0, 3, 3, 1 );
	frame.scale = 10.0f;
	frame.width = 200.0f;
	frame.height = 200.0f;
	play::tiling_pictures ( bench.game, bench.map, play::drawing_place ( bench.game, bench.map ), frame, drawn );

	for ( int32_t i = 1; i < drawn.count ( ); i++ )
		ordered = ordered && drawn [ i ].center [ 1 ] >= drawn [ i - 1 ].center [ 1 ];

	if ( !report.expect ( drawn.count ( ) == 9 && ordered, "nine diamonds draw from the top of the screen down, so near tiles cover far ones" ) )
		return;

	const code::module_picture& near = drawn [ 8 ];
	const code::module_picture& far = drawn [ 0 ];

	report.expect ( stock::abs ( near.size [ 0 ] - 20.0f ) < 0.1f && stock::abs ( near.size [ 1 ] - 30.0f ) < 0.1f && near.center [ 0 ] == 100.0f && stock::abs ( near.center [ 1 ] - 85.0f ) < 0.1f, "the cell at 0, 0 stands on the map's place, its art three units tall" );
	report.expect ( far.center [ 0 ] == 100.0f && stock::abs ( near.center [ 1 ] - far.center [ 1 ] - 20.0f ) < 1e-4f, "and the cell at 2, 2 stands two units above it" );

}

void tests::tilework_shapes_hold_and_open_tiles_do_not ( check& report ) {

	tilework_bench bench;
	const char* rules = "lathe tiles 1\ntile 2 shape 0 0 1 0 1 1\ntile 3 open\ntile 4 shape 0 0.25 1 0.25 1 0.5 0 0.5\n";

	if ( !tilework_bench_start ( report, bench, rules, lathe::GRID_2D_SQUARE, 5, 2 ) )
		return;

	for ( int32_t x = 0; x < 5; x++ )
		play::tiling_lay ( bench.game, bench.map, x, 1, 1, 1, static_cast < uint32_t > ( x ) );

	float slope = tilework_fall ( bench, 2.25f, 10.0f );
	float ledge = tilework_fall ( bench, 4.5f, 10.0f );
	stock::writer said;

	said.add ( "a ray down onto a slope a quarter of the way along meets it a quarter up, " ).real ( slope ).add ( ", and one onto a ledge meets it halfway up, " ).real ( ledge );
	report.expect ( stock::abs ( slope - 1.25f ) < 1.0e-4f && stock::abs ( ledge - 1.5f ) < 1.0e-4f, said.get ( ) );
	report.expect ( stock::abs ( tilework_fall ( bench, 1.5f, 10.0f ) - 2.0f ) < 1.0e-4f && tilework_fall ( bench, 3.5f, 10.0f ) == -100.0f, "a tile without a rule is whole, and an open one lets the ray through" );

	uint8_t* cell = world::world_write ( bench.game, bench.map, bench.game.types.tile_map_2d );
	const uint32_t grids [ 3 ] = { lathe::GRID_2D_DIAMOND, lathe::GRID_2D_HEX_ROWS, lathe::GRID_2D_HEX_COLUMNS };
	const float places [ 3 ] [ 4 ] = { { 0.0f, 1.0f, 0.25f, 0.75f }, { 0.5f, 1.0f, 0.75f, 0.875f }, { 0.5f, 1.0f, 0.875f, 0.75f } };

	for ( int32_t g = 0; g < 3; g++ ) {

		play::tiling_lay ( bench.game, bench.map, 0, 0, 5, 2, 0 );
		play::tiling_lay ( bench.game, bench.map, 0, 0, 1, 1, 1 );
		stock::bytes_copy ( cell + 80, &grids [ g ], 4 );

		float top = tilework_fall ( bench, places [ g ] [ 0 ], 10.0f );
		float side = tilework_fall ( bench, places [ g ] [ 2 ], 10.0f );
		stock::writer line;

		line.add ( g == 0 ? "a diamond" : g == 1 ? "a hexagon standing on a corner" : "a hexagon lying on a side" ).add ( " holds along its own outline: " ).real ( top ).add ( " in the middle and " ).real ( side ).add ( " toward its side" );
		report.expect ( stock::abs ( top - places [ g ] [ 1 ] ) < 1.0e-4f && stock::abs ( side - places [ g ] [ 3 ] ) < 1.0e-4f, line.get ( ) );

	}

	play::tilework_form form;
	play::tiling_map map;
	stock::vector2 turned [ TILEWORK_CORNERS_MOST ];

	form.count = 3;
	form.corners [ 0 ] = { 0.0f, 0.0f };
	form.corners [ 1 ] = { 1.0f, 0.0f };
	form.corners [ 2 ] = { 1.0f, 1.0f };
	play::tiling_form ( map, form, TILING_FLIP_X, turned );
	report.expect ( turned [ 2 ].x == -0.5f && turned [ 2 ].y == 0.5f, "a tile flipped across has its shape flipped with it" );
	play::tiling_form ( map, form, TILING_FLIP_X | TILING_FLIP_DIAGONAL, turned );
	report.expect ( turned [ 0 ].x == -0.5f && turned [ 0 ].y == 0.5f && turned [ 2 ].x == 0.5f && turned [ 2 ].y == -0.5f, "and one turned a quarter clockwise has its lower left corner at the upper left" );

}

void tests::tilework_physics_follows_the_rules_and_the_grid ( check& report ) {

	tilework_bench bench;
	const char* open = "lathe tiles 1\ntile 1 open\n";
	const uint32_t grid = lathe::GRID_2D_DIAMOND;

	if ( !tilework_bench_start ( report, bench, "lathe tiles 1\n", lathe::GRID_2D_SQUARE, 2, 2 ) )
		return;

	play::tiling_lay ( bench.game, bench.map, 0, 0, 1, 1, 1 );

	float whole = tilework_fall ( bench, 0.25f, 10.0f );

	stock::bytes_copy ( world::world_write ( bench.game, bench.map, bench.game.types.tile_map_2d ) + 80, &grid, 4 );

	float turned = tilework_fall ( bench, 0.25f, 10.0f );

	report.expect ( whole == 1.0f && stock::abs ( turned - 0.75f ) < 1.0e-4f, "a map changed to diamonds holds along them at once, with the same tiles" );
	os::file_replace ( stock::path_join ( bench.root, stock::text ( "land.tiles" ) ), open, stock::length ( open ) );
	play::tilework_forget ( animation::shelf_full ( "land.tiles" ) );
	report.expect ( tilework_fall ( bench, 0.25f, 10.0f ) == -100.0f, "and a tile opened in the rules file lets things through as soon as the file is read again" );

}

void tests::tilework_events_lay_tiles_that_fit ( check& report ) {

	tilework_bench bench;
	world::schedule plan;
	const char* rules = "lathe tiles 1\nblend \"pipe\"\nfit 1 \"...\" \"1.1\" \"...\"\nfit 2 \"...\" \"0.1\" \"...\"\nfit 3 \"...\" \"1.0\" \"...\"\nfit 4 \"...\" \"...\" \"...\"\n";

	if ( !tilework_bench_start ( report, bench, rules, lathe::GRID_2D_SQUARE, 6, 2 ) )
		return;

	play::laying_add ( plan, &bench.game.types );
	world::schedule_build ( plan );

	lathe::lay_2d lay;
	const uint32_t whole [ 6 ] = { 0, 2, 1, 1, 3, 0 };
	const uint32_t cut [ 6 ] = { 0, 4, 0, 2, 3, 0 };

	stock::bytes_copy ( &lay.map, &bench.map, 8 );
	lay.x = 1;
	lay.width = 4;
	lay.tile = 4;
	world::events_post ( bench.game, bench.game.types.lay_2d, &lay, sizeof ( lay ) );
	world::schedule_run_phase ( plan, bench.game, world::phase::AFTER_TICK, nullptr );
	report.expect ( tilework_row_is ( bench, 0, whole, 6 ), "an event lays four cells of pipe, and each takes the piece that joins its neighbors" );
	lay.x = 2;
	lay.width = 1;
	lay.tile = 0;
	world::events_post ( bench.game, bench.game.types.lay_2d, &lay, sizeof ( lay ) );
	world::schedule_run_phase ( plan, bench.game, world::phase::AFTER_TICK, nullptr );
	report.expect ( tilework_row_is ( bench, 0, cut, 6 ), "and one with tile 0 takes a cell out, leaving two ends" );

	const float point [ 2 ] = { 3.4f, 0.2f };
	float middle [ 2 ] = { };
	int32_t cell [ 2 ] = { -1, -1 };

	report.expect ( play::laying_tile_cell ( bench.game, bench.map, point, cell ) && cell [ 0 ] == 3 && cell [ 1 ] == 0 && play::laying_tile_at ( bench.game, bench.map, 3, 0 ) == 2 && play::laying_tile_middle ( bench.game, bench.map, 3, 0, middle ) && middle [ 0 ] == 3.5f && middle [ 1 ] == 0.5f, "game code reads the cell under a point, its tile and its middle" );
	report.expect ( !play::laying_tile_cell ( bench.game, world::entity ( ), point, cell ) && play::laying_tile_at ( bench.game, world::entity ( ), 0, 0 ) == 0, "and nothing from an entity that is no map" );

}

void tests::tilework_tests ( suite& into ) {

	into.add ( "tilework_files_say_what_is_wrong", tilework_files_say_what_is_wrong );
	into.add ( "tilework_palette_names_a_broken_file", tilework_palette_names_a_broken_file );
	into.add ( "tilework_every_asset_kind_has_a_name", tilework_every_asset_kind_has_a_name );
	into.add ( "tilework_files_come_back_as_written", tilework_files_come_back_as_written );
	into.add ( "tilework_blends_fit_their_neighbors", tilework_blends_fit_their_neighbors );
	into.add ( "tilework_blends_fit_hexagons", tilework_blends_fit_hexagons );
	into.add ( "tilework_weights_share_out_the_same_places", tilework_weights_share_out_the_same_places );
	into.add ( "tilework_runs_show_their_frames", tilework_runs_show_their_frames );
	into.add ( "tilework_diamonds_leave_no_pixel_between_them", tilework_diamonds_leave_no_pixel_between_them );
	into.add ( "tilework_grids_give_each_point_one_cell", tilework_grids_give_each_point_one_cell );
	into.add ( "tilework_diamonds_draw_back_to_front", tilework_diamonds_draw_back_to_front );
	into.add ( "tilework_shapes_hold_and_open_tiles_do_not", tilework_shapes_hold_and_open_tiles_do_not );
	into.add ( "tilework_physics_follows_the_rules_and_the_grid", tilework_physics_follows_the_rules_and_the_grid );
	into.add ( "tilework_events_lay_tiles_that_fit", tilework_events_lay_tiles_that_fit );

}