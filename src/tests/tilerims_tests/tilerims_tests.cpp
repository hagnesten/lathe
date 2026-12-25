#include "tests/tilerims_tests/tilerims_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/tilewalking_tests/tilewalking_tests.h"
#include "tests/tilework_tests/tilework_tests.h"
#include "play/bodies/bodies.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

double tests::tilerims_area ( const play::tilerims_rims& rims, int32_t which ) {

	int32_t first = which > 0 ? rims.ends [ which - 1 ] : 0;
	int32_t end = rims.ends [ which ];
	double area = 0.0;

	for ( int32_t i = first; i < end; i++ ) {

		stock::vector2 a = rims.points [ i ];
		stock::vector2 b = rims.points [ i + 1 < end ? i + 1 : first ];

		area += ( static_cast < double > ( a.x ) * static_cast < double > ( b.y ) - static_cast < double > ( b.x ) * static_cast < double > ( a.y ) ) * 0.5;

	}

	return area;

}

double tests::tilerims_total ( const play::tilerims_rims& rims ) {

	double area = 0.0;

	for ( int32_t r = 0; r < rims.ends.count ( ); r++ )
		area += tilerims_area ( rims, r );

	return area;

}

double tests::tilerims_solid_area ( const play::tiling_map& map ) {

	stock::list < play::tiling_solid > solids;
	double area = 0.0;

	play::tiling_solids ( map, solids );

	for ( const play::tiling_solid& solid : solids ) {

		double one = 0.0;

		for ( int32_t c = 0; c < solid.count; c++ ) {

			stock::vector2 a = solid.corners [ c ];
			stock::vector2 b = solid.corners [ ( c + 1 ) % solid.count ];

			one += ( static_cast < double > ( a.x ) * static_cast < double > ( b.y ) - static_cast < double > ( b.x ) * static_cast < double > ( a.y ) ) * 0.5;

		}

		area += one < 0.0 ? -one : one;

	}

	return area;

}

void tests::tilerims_join ( world::world& game, world::entity map ) {

	lathe::tile_map_2d made;

	stock::bytes_copy ( &made, world::world_read ( game, map, game.types.tile_map_2d ), sizeof ( made ) );
	made.joined = true;
	stock::bytes_copy ( world::world_write ( game, map, game.types.tile_map_2d ), &made, sizeof ( made ) );

}

void tests::tilerims_go_around_tiles_once ( check& report ) {

	const char* ring =
		"####"
		"#..#"
		"####";
	const char* corner =
		"#."
		".#";
	world::world game;
	play::tiling_map map;
	play::tilerims_rims rims;

	world::world_start ( game );
	play::tiling_read ( game, tilewalking_map ( game, ring, 4, 3, lathe::GRID_2D_SQUARE, true ), map );
	play::tilerims_trace ( map, rims );

	if ( report.expect ( rims.ends.count ( ) == 2 && rims.points.count ( ) == 8, "a ring of tiles has one outline outside and one around its hole, of four corners each" ) )
		report.expect ( tilerims_area ( rims, 0 ) * tilerims_area ( rims, 1 ) == -24.0, "which go opposite ways around twelve and two cells" );

	play::tiling_read ( game, tilewalking_map ( game, corner, 2, 2, lathe::GRID_2D_SQUARE, true ), map );
	play::tilerims_trace ( map, rims );

	if ( report.expect ( rims.ends.count ( ) == 2 && rims.points.count ( ) == 8, "two tiles that touch at a corner keep an outline each" ) )
		report.expect ( tilerims_area ( rims, 0 ) == 1.0 && tilerims_area ( rims, 1 ) == 1.0, "of one cell" );

	play::tiling_read ( game, tilewalking_map ( game, "....", 2, 2, lathe::GRID_2D_SQUARE, true ), map );
	play::tilerims_trace ( map, rims );
	report.expect ( rims.ends.empty ( ) && rims.points.empty ( ), "and an empty map has none" );

}

void tests::tilerims_fit_every_grid ( check& report ) {

	const uint32_t grids [ 4 ] = { lathe::GRID_2D_SQUARE, lathe::GRID_2D_DIAMOND, lathe::GRID_2D_HEX_ROWS, lathe::GRID_2D_HEX_COLUMNS };
	stock::random_state random = stock::random_seeded ( 23 );

	for ( uint32_t grid : grids ) {

		int32_t wrong = 0;

		for ( int32_t round = 0; round < 30; round++ ) {

			world::world game;
			play::tiling_map map;
			play::tilerims_rims rims;
			char drawn [ 81 ] = { };

			for ( int32_t i = 0; i < 80; i++ )
				drawn [ i ] = stock::random_below ( random, 2 ) == 0 ? '#' : '.';

			world::world_start ( game );
			play::tiling_read ( game, tilewalking_map ( game, drawn, 10, 8, grid, true ), map );
			play::tilerims_trace ( map, rims );
			wrong += stock::abs ( tilerims_total ( rims ) - tilerims_solid_area ( map ) ) > 0.001 ? 1 : 0;

		}

		report.same ( wrong, 0, stock::writer ( ).add ( "on grid " ).number ( static_cast < int32_t > ( grid ) ).add ( " the outlines of random maps hold exactly the area of their tiles" ).get ( ) );

	}

}

void tests::tilerims_follow_tile_shapes ( check& report ) {

	tilework_bench bench;
	const char* rules = "lathe tiles 1\ntile 2 shape 0 0 1 0 1 1\ntile 3 open\ntile 4 shape 0 0 1 0 1 0.5 0 0.5\n";
	play::tiling_map map;
	play::tilerims_rims rims;

	if ( !tilework_bench_start ( report, bench, rules, lathe::GRID_2D_SQUARE, 5, 2 ) )
		return;

	for ( int32_t x = 0; x < 5; x++ )
		play::tiling_lay ( bench.game, bench.map, x, 0, 1, 1, 1 );

	play::tiling_lay ( bench.game, bench.map, 0, 1, 1, 1, 2 );
	play::tiling_lay ( bench.game, bench.map, 1, 1, 1, 1, 1 );
	play::tiling_lay ( bench.game, bench.map, 2, 1, 1, 1, 4 );
	play::tiling_lay ( bench.game, bench.map, 3, 1, 1, 1, 3 );
	play::tiling_read ( bench.game, bench.map, map );
	play::tilerims_trace ( map, rims );
	report.expect ( rims.ends.count ( ) == 1 && stock::abs ( tilerims_total ( rims ) - 7.0 ) < 1.0e-6, "a slope, a whole tile, a ledge and an open tile on a floor share one outline" );
	report.same ( rims.points.count ( ), 9, "with a corner only where it bends, and none inside where the ledge meets the whole tile" );

	float before [ 4 ] = { };
	const float places [ 4 ] = { 0.5f, 1.5f, 2.5f, 3.5f };

	for ( int32_t i = 0; i < 4; i++ )
		before [ i ] = tilework_fall ( bench, places [ i ], 10.0f );

	tilerims_join ( bench.game, bench.map );

	for ( int32_t i = 0; i < 4; i++ ) {

		float after = tilework_fall ( bench, places [ i ], 10.0f );

		report.expect ( stock::abs ( after - before [ i ] ) < 1.0e-4f, stock::writer ( ).add ( "a ray down at " ).real ( places [ i ] ).add ( " meets the joined map where it met the separate tiles, " ).real ( after ).add ( " and " ).real ( before [ i ] ).get ( ) );

	}

}

void tests::tilerims_hold_bodies_like_boxes ( check& report ) {

	const char* ground = "####################";

	for ( int32_t mirrored = 0; mirrored < 2; mirrored++ ) {

		bodies_bench bench;

		bodies_bench_start ( bench );

		world::entity map = tilewalking_map ( bench.game, ground, 10, 2, lathe::GRID_2D_SQUARE, true );

		tilerims_join ( bench.game, map );

		if ( mirrored )
			bodies_size ( bench.game, map, -1.0f, 1.0f, 1.0f );

		world::entity ball = bodies_flat ( bench.game, mirrored ? -4.3 : 4.3, 5.0, lathe::COLLIDER_2D_CIRCLE, true );
		world::entity box = bodies_flat ( bench.game, mirrored ? -7.0 : 7.0, 5.0, lathe::COLLIDER_2D_BOX, true );
		double ball_at [ 2 ] = { };
		double box_at [ 2 ] = { };

		bodies_run ( bench, 180 );
		stock::bytes_copy ( ball_at, world::world_read ( bench.game, ball, bench.game.types.position_2d ), 16 );
		stock::bytes_copy ( box_at, world::world_read ( bench.game, box, bench.game.types.position_2d ), 16 );
		report.expect ( stock::abs ( ball_at [ 1 ] - 2.5 ) < 0.02 && stock::abs ( box_at [ 1 ] - 2.5 ) < 0.02, stock::writer ( ).add ( mirrored ? "a mirrored joined map holds them too, at " : "a ball and a box rest on a joined map, at " ).real ( ball_at [ 1 ] ).add ( " and " ).real ( box_at [ 1 ] ).get ( ) );

		stock::list < stock::vector3d > lines;

		report.expect ( play::bodies_collider_lines ( bench.game, map, lines ) && lines.count ( ) == 8, "and the scene view draws its one outline" );

	}

}

void tests::tilerims_let_boxes_slide_over_seams ( check& report ) {

	char drawn [ 121 ] = { };
	double rise [ 2 ] = { };
	double slowest [ 2 ] = { };

	for ( int32_t i = 0; i < 120; i++ )
		drawn [ i ] = i < 60 || i % 2 == 0 ? '#' : '.';

	for ( int32_t joined = 0; joined < 2; joined++ ) {

		bodies_bench bench;

		bodies_bench_start ( bench );

		world::entity map = tilewalking_map ( bench.game, drawn, 60, 2, lathe::GRID_2D_SQUARE, true );

		if ( joined )
			tilerims_join ( bench.game, map );

		world::entity box = bodies_flat ( bench.game, 2.0, 2.5, lathe::COLLIDER_2D_BOX, true );
		lathe::collider_2d collider;
		lathe::rigid_body_2d body;

		collider.friction = 0.0f;
		body.velocity = { 12.0f, 0.0f };
		stock::bytes_copy ( world::world_write ( bench.game, box, bench.game.types.collider_2d ), &collider, sizeof ( collider ) );
		stock::bytes_copy ( world::world_write ( bench.game, box, bench.game.types.rigid_body_2d ), &body, sizeof ( body ) );
		slowest [ joined ] = 12.0;

		for ( int32_t tick = 0; tick < 240; tick++ ) {

			double at [ 2 ] = { };

			bodies_run ( bench, 1 );
			stock::bytes_copy ( at, world::world_read ( bench.game, box, bench.game.types.position_2d ), 16 );
			stock::bytes_copy ( &body, world::world_read ( bench.game, box, bench.game.types.rigid_body_2d ), sizeof ( body ) );
			rise [ joined ] = stock::max ( rise [ joined ], stock::abs ( at [ 1 ] - 2.5 ) );
			slowest [ joined ] = stock::min ( slowest [ joined ], static_cast < double > ( body.velocity.x ) );

		}

	}

	report.expect ( rise [ 1 ] < 0.02 && slowest [ 1 ] > 11.99, stock::writer ( ).add ( "a box sliding over forty-eight joined tiles stays within " ).real ( rise [ 1 ] ).add ( " of the floor and never slower than " ).real ( slowest [ 1 ] ).add ( " of 12, against " ).real ( rise [ 0 ] ).add ( " and " ).real ( slowest [ 0 ] ).add ( " over separate boxes" ).get ( ) );

}

void tests::tilerims_tests ( suite& into ) {

	into.add ( "tilerims_go_around_tiles_once", tilerims_go_around_tiles_once );
	into.add ( "tilerims_fit_every_grid", tilerims_fit_every_grid );
	into.add ( "tilerims_follow_tile_shapes", tilerims_follow_tile_shapes );
	into.add ( "tilerims_hold_bodies_like_boxes", tilerims_hold_bodies_like_boxes );
	into.add ( "tilerims_let_boxes_slide_over_seams", tilerims_let_boxes_slide_over_seams );

}