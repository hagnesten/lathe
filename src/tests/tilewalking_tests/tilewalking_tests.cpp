#include "tests/tilewalking_tests/tilewalking_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/tiling_tests/tiling_tests.h"
#include "play/drawing/drawing.h"
#include "play/tilewalking/tilewalking.h"
#include "play/tiling/tiling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

world::entity tests::tilewalking_map ( world::world& game, const char* drawn, int32_t width, int32_t height, uint32_t grid, bool solid ) {

	world::entity one = tiling_map_make ( game, static_cast < uint32_t > ( width ), static_cast < uint32_t > ( height ), nullptr );
	lathe::tile_map_2d map;

	stock::bytes_copy ( &map, world::world_read ( game, one, game.types.tile_map_2d ), sizeof ( map ) );
	map.grid = grid;
	map.solid = solid;
	stock::bytes_copy ( world::world_write ( game, one, game.types.tile_map_2d ), &map, sizeof ( map ) );

	for ( int32_t i = 0; i < width * height; i++ )
		if ( drawn [ i ] == '#' )
			play::tiling_set ( game, one, i % width, height - 1 - i / width, 1 );

	return one;

}

world::entity tests::tilewalking_agent ( world::world& game, double x, double y, float to_x, float to_y ) {

	world::entity one = drawing_entity ( game, x, y, 0.0 );
	lathe::nav_agent_2d agent;

	agent.target = { to_x, to_y };
	agent.going = true;
	stock::bytes_copy ( world::world_add ( game, one, game.types.nav_agent_2d ), &agent, sizeof ( agent ) );

	return one;

}

lathe::nav_agent_2d tests::tilewalking_read ( const world::world& game, world::entity one ) {

	lathe::nav_agent_2d read;

	stock::bytes_copy ( &read, world::world_read ( game, one, game.types.nav_agent_2d ), sizeof ( read ) );

	return read;

}

void tests::tilewalking_send ( world::world& game, world::entity one, float x, float y ) {

	lathe::nav_agent_2d agent = tilewalking_read ( game, one );

	agent.target = { x, y };
	stock::bytes_copy ( world::world_write ( game, one, game.types.nav_agent_2d ), &agent, sizeof ( agent ) );

}

int32_t tests::tilewalking_run ( world::world& game, world::entity one, world::entity map, bool& clear ) {

	for ( int32_t tick = 1; tick <= TILEWALKING_TESTS_TICKS; tick++ ) {

		stock::list < play::tilewalking_ground > grounds;
		int32_t x = 0;
		int32_t y = 0;

		play::tilewalking_step ( game, TILEWALKING_TESTS_STEP );

		int32_t ground = play::tilewalking_ground_add ( game, map, grounds );
		stock::vector3d at = play::drawing_place ( game, one ).position;

		clear = clear && ground >= 0 && play::tiling_cell_of ( grounds [ ground ].map, grounds [ ground ].placed, at.x, at.y, x, y ) && play::tilewalking_open ( grounds [ ground ], x, y );

		if ( tilewalking_read ( game, one ).state != lathe::NAV_AGENT_MOVING )
			return tick;

	}

	return -1;

}

void tests::tilewalking_layout_matches_the_sdk ( check& report ) {

	world::world game;
	lathe::nav_agent_2d agent;

	world::world_start ( game );

	const world::type_record* agents = world::types_at ( game.types, game.types.nav_agent_2d );

	report.expect ( agents && agents->size == static_cast < int32_t > ( sizeof ( agent ) ), "nav_agent_2d has the SDK's size" );
	report.expect ( agents && stock::bytes_equal ( agents->defaults.data ( ) + 8, reinterpret_cast < const uint8_t* > ( &agent ) + 8, 20 ), "and its defaults" );

}

void tests::tilewalking_goes_around_walls ( check& report ) {

	const char* drawn =
		"........"
		"...#...."
		"...#...."
		"...#...."
		"...#....";
	world::world game;
	bool clear = true;

	world::world_start ( game );

	world::entity map = tilewalking_map ( game, drawn, 8, 5, lathe::GRID_2D_SQUARE, true );
	world::entity one = tilewalking_agent ( game, 1.5, 0.5, 6.25f, 0.75f );
	int32_t ticks = tilewalking_run ( game, one, map, clear );
	stock::vector3d at = play::drawing_place ( game, one ).position;

	report.expect ( ticks > 0 && tilewalking_read ( game, one ).state == lathe::NAV_AGENT_ARRIVED, "an agent walks a solid map's open cells to its target" );
	report.expect ( stock::abs ( at.x - 6.25 ) < 0.06 && stock::abs ( at.y - 0.75 ) < 0.06, "and stops where it was sent, not at the middle of the cell" );
	report.expect ( clear, "without ever standing in a wall" );
	report.expect ( ticks > 60 * 9 / 4, "the way around is longer than the straight line" );
	tilewalking_send ( game, one, 1.5f, 0.5f );
	report.expect ( tilewalking_run ( game, one, map, clear ) > 0 && tilewalking_read ( game, one ).state == lathe::NAV_AGENT_ARRIVED && clear, "a new target sends it back" );

}

void tests::tilewalking_never_cuts_a_corner ( check& report ) {

	const char* drawn =
		"..."
		".#."
		"...";
	const char* pinched =
		"#."
		".#";

	for ( int32_t diagonal = 0; diagonal < 2; diagonal++ ) {

		world::world game;
		play::tilewalking_search search;
		stock::list < play::tilewalking_ground > grounds;
		bool steps = true;

		world::world_start ( game );

		int32_t ground = play::tilewalking_ground_add ( game, tilewalking_map ( game, drawn, 3, 3, lathe::GRID_2D_SQUARE, true ), grounds );
		bool found = ground >= 0 && play::tilewalking_find ( grounds [ ground ], diagonal == 1, 0, 8, search );

		report.expect ( found && search.cells.count ( ) == 5, diagonal == 1 ? "a wall's corner is walked around even with diagonal steps on" : "and with them off" );

		for ( int32_t i = 1; i < search.cells.count ( ); i++ )
			steps = steps && ( search.cells [ i ] % 3 == search.cells [ i - 1 ] % 3 || search.cells [ i ] / 3 == search.cells [ i - 1 ] / 3 );

		report.expect ( steps, "each step beside the wall is straight" );
		grounds.clear ( );
		ground = play::tilewalking_ground_add ( game, tilewalking_map ( game, pinched, 2, 2, lathe::GRID_2D_SQUARE, true ), grounds );
		report.expect ( ground >= 0 && !play::tilewalking_find ( grounds [ ground ], diagonal == 1, 0, 3, search ), "and two walls that touch at a corner let nothing through" );

	}

}

void tests::tilewalking_walks_every_grid ( check& report ) {

	const char* drawn =
		"......"
		".####."
		"......"
		".####."
		"......";
	const uint32_t grids [ 4 ] = { lathe::GRID_2D_SQUARE, lathe::GRID_2D_DIAMOND, lathe::GRID_2D_HEX_ROWS, lathe::GRID_2D_HEX_COLUMNS };

	for ( uint32_t grid : grids ) {

		world::world game;
		stock::list < play::tilewalking_ground > grounds;
		double from_x = 0.0;
		double from_y = 0.0;
		double to_x = 0.0;
		double to_y = 0.0;
		bool clear = true;

		world::world_start ( game );

		world::entity map = tilewalking_map ( game, drawn, 6, 5, grid, true );
		int32_t ground = play::tilewalking_ground_add ( game, map, grounds );

		if ( !report.expect ( ground >= 0, "the map can be walked" ) )
			return;

		play::tiling_cell_center ( grounds [ ground ].map, grounds [ ground ].placed, 2, 0, from_x, from_y );
		play::tiling_cell_center ( grounds [ ground ].map, grounds [ ground ].placed, 3, 4, to_x, to_y );

		world::entity one = tilewalking_agent ( game, from_x, from_y, static_cast < float > ( to_x ), static_cast < float > ( to_y ) );
		int32_t ticks = tilewalking_run ( game, one, map, clear );

		report.expect ( ticks > 0 && clear && tilewalking_read ( game, one ).state == lathe::NAV_AGENT_ARRIVED, stock::writer ( ).add ( "grid " ).number ( static_cast < int32_t > ( grid ) ).add ( " is walked from side to side around its walls, in " ).number ( ticks ).add ( clear ? " ticks" : " ticks, through a wall" ).get ( ) );

	}

}

void tests::tilewalking_follows_a_map_that_changes ( check& report ) {

	const char* drawn =
		"....."
		"....."
		".....";
	world::world game;
	bool clear = true;

	world::world_start ( game );

	world::entity map = tilewalking_map ( game, drawn, 5, 3, lathe::GRID_2D_SQUARE, true );
	world::entity one = tilewalking_agent ( game, 0.5, 1.5, 4.5f, 1.5f );

	for ( int32_t i = 0; i < 6; i++ )
		play::tilewalking_step ( game, TILEWALKING_TESTS_STEP );

	stock::list < stock::vector2 > before;
	stock::list < stock::vector2 > after;

	play::tilewalking_path ( game, one, before );
	play::tiling_set ( game, map, 2, 1, 1 );
	play::tiling_set ( game, map, 2, 0, 1 );
	report.expect ( tilewalking_run ( game, one, map, clear ) > 0 && clear && tilewalking_read ( game, one ).state == lathe::NAV_AGENT_ARRIVED, "a wall built across its way is walked around" );
	play::tilewalking_path ( game, one, after );

	bool straight = before.count ( ) == 4;
	bool over = false;

	for ( const stock::vector2& point : before )
		straight = straight && point.y == 1.5f;

	for ( const stock::vector2& point : after )
		over = over || ( point.x == 2.5f && point.y == 2.5f );

	report.expect ( straight && over, "on a path found again, over the wall's open end instead of straight across" );

	world::world floor;

	world::world_start ( floor );

	world::entity laid = tilewalking_map ( floor, "###..###..", 5, 2, lathe::GRID_2D_SQUARE, false );
	world::entity two = tilewalking_agent ( floor, 0.5, 0.5, 2.5f, 1.5f );
	lathe::nav_agent_2d agent = tilewalking_read ( floor, two );

	play::tilewalking_step ( floor, TILEWALKING_TESTS_STEP );
	report.expect ( tilewalking_read ( floor, two ).state == lathe::NAV_AGENT_BLOCKED, "a map that is not solid has to be named" );
	stock::bytes_copy ( &agent.map, &laid, sizeof ( agent.map ) );
	stock::bytes_copy ( world::world_write ( floor, two, floor.types.nav_agent_2d ), &agent, sizeof ( agent ) );
	report.expect ( tilewalking_run ( floor, two, laid, clear ) > 0 && clear && tilewalking_read ( floor, two ).state == lathe::NAV_AGENT_ARRIVED, "and then its tiles are the ground" );

}

void tests::tilewalking_stops_near_what_it_cannot_reach ( check& report ) {

	const char* drawn =
		"...#."
		"...#."
		"...#.";
	world::world game;
	bool clear = true;

	world::world_start ( game );

	world::entity map = tilewalking_map ( game, drawn, 5, 3, lathe::GRID_2D_SQUARE, true );
	world::entity one = tilewalking_agent ( game, 0.5, 0.5, 4.5f, 1.5f );
	int32_t ticks = tilewalking_run ( game, one, map, clear );
	stock::vector3d at = play::drawing_place ( game, one ).position;

	report.expect ( ticks > 0 && clear && tilewalking_read ( game, one ).state == lathe::NAV_AGENT_BLOCKED, "a target behind a wall leaves the agent blocked" );
	report.expect ( stock::abs ( at.x - 2.5 ) < 0.01 && stock::abs ( at.y - 1.5 ) < 0.01, "as near to it as the open cells go" );
	play::tilewalking_step ( game, TILEWALKING_TESTS_STEP );
	report.expect ( play::drawing_place ( game, one ).position.x == at.x, "where it stays" );
	play::tiling_set ( game, map, 3, 2, 0 );
	report.expect ( tilewalking_run ( game, one, map, clear ) > 0 && clear && tilewalking_read ( game, one ).state == lathe::NAV_AGENT_ARRIVED, "until a way opens" );
	tilewalking_send ( game, one, 40.0f, 1.0f );
	play::tilewalking_step ( game, TILEWALKING_TESTS_STEP );
	report.expect ( tilewalking_read ( game, one ).state == lathe::NAV_AGENT_BLOCKED, "a target off the map is refused at once" );

}

void tests::tilewalking_finds_the_shortest_way ( check& report ) {

	const uint32_t grids [ 3 ] = { lathe::GRID_2D_SQUARE, lathe::GRID_2D_HEX_ROWS, lathe::GRID_2D_HEX_COLUMNS };
	stock::random_state random = stock::random_seeded ( 11 );
	int32_t reached = 0;
	int32_t wrong = 0;

	for ( int32_t round = 0; round < 120; round++ ) {

		world::world game;
		char drawn [ 121 ] = { };
		stock::list < play::tilewalking_ground > grounds;
		play::tilewalking_search search;
		stock::list < int32_t > costs;
		uint32_t grid = grids [ round % 3 ];

		for ( int32_t i = 0; i < 120; i++ )
			drawn [ i ] = stock::random_below ( random, 10 ) < 3 ? '#' : '.';

		world::world_start ( game );

		int32_t ground = play::tilewalking_ground_add ( game, tilewalking_map ( game, drawn, 12, 10, grid, true ), grounds );

		if ( ground < 0 || !play::tilewalking_open ( grounds [ ground ], 0, 0 ) || !play::tilewalking_open ( grounds [ ground ], 11, 9 ) )
			continue;

		costs.fill ( 120, 1000000 );
		costs [ 0 ] = 0;

		for ( bool changed = true; changed; ) {

			changed = false;

			for ( int32_t cell = 0; cell < 120; cell++ )
				for ( int32_t i = 0; i < 9 && costs [ cell ] < 1000000; i++ ) {

					int32_t x = cell % 12;
					int32_t y = cell / 12;

					if ( !play::tiling_neighbor ( grounds [ ground ].map, i / 3, i % 3, x, y ) || !play::tilewalking_open ( grounds [ ground ], x, y ) )
						continue;

					bool corner = grid == lathe::GRID_2D_SQUARE && x != cell % 12 && y != cell / 12;
					int32_t cost = costs [ cell ] + ( corner ? 14 : 10 );

					if ( ( corner && ( !play::tilewalking_open ( grounds [ ground ], x, cell / 12 ) || !play::tilewalking_open ( grounds [ ground ], cell % 12, y ) ) ) || cost >= costs [ y * 12 + x ] )
						continue;

					costs [ y * 12 + x ] = cost;
					changed = true;

				}

		}

		bool found = play::tilewalking_find ( grounds [ ground ], true, 0, 119, search );

		wrong += found != ( costs [ 119 ] < 1000000 ) || ( found && search.best [ 119 ] != costs [ 119 ] ) ? 1 : 0;
		reached += found ? 1 : 0;

	}

	report.same ( wrong, 0, "on random maps every way found is as short as trying them all gives" );
	report.expect ( reached >= 10, stock::writer ( ).add ( "with a way through in " ).number ( reached ).add ( " of them" ).get ( ) );

}

void tests::tilewalking_tests ( suite& into ) {

	into.add ( "tilewalking_layout_matches_the_sdk", tilewalking_layout_matches_the_sdk );
	into.add ( "tilewalking_goes_around_walls", tilewalking_goes_around_walls );
	into.add ( "tilewalking_never_cuts_a_corner", tilewalking_never_cuts_a_corner );
	into.add ( "tilewalking_walks_every_grid", tilewalking_walks_every_grid );
	into.add ( "tilewalking_follows_a_map_that_changes", tilewalking_follows_a_map_that_changes );
	into.add ( "tilewalking_stops_near_what_it_cannot_reach", tilewalking_stops_near_what_it_cannot_reach );
	into.add ( "tilewalking_finds_the_shortest_way", tilewalking_finds_the_shortest_way );

}