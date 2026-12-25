#include "play/tilewalking/tilewalking.h"
#include "play/drawing/drawing.h"
#include "play/navigating/navigating.h"
#include "play/sharing/sharing.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void play::tilewalking_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, TILEWALKING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( TILEWALKING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = tilewalking_tick;
	made.module = -1;

	if ( types ) {

		const int32_t writes [ 3 ] = { types->position, types->rotation, types->nav_agent_2d };

		sharing_reads ( *types, made.reads );

		if ( types->tile_map_2d >= 0 )
			made.reads.push ( types->tile_map_2d );

		for ( int32_t type : writes )
			if ( type >= 0 )
				made.writes.push ( type );

	}

	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::tilewalking_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = in.types.tick >= 0 ? world::resource_read ( in, in.types.tick ) : nullptr;
	double step = TILEWALKING_STEP;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( step > 0.0 )
		tilewalking_step ( in, static_cast < float > ( step ) );

}

void play::tilewalking_step ( world::world& in, float step ) {

	stock::list < world::entity > found;
	stock::list < tilewalking_ground > grounds;
	stock::list < tilewalking_walker > walkers;
	tilewalking_search search;

	if ( in.types.nav_agent_2d < 0 || in.types.tile_map_2d < 0 )
		return;

	navigating_sorted ( in, in.types.nav_agent_2d, found );
	walkers.resize ( found.count ( ) );

	for ( int32_t i = 0; i < found.count ( ); i++ ) {

		tilewalking_walker& walker = walkers [ i ];
		lathe::nav_agent_2d& agent = walker.agent;

		walker.one = found [ i ];
		stock::bytes_copy ( &agent, world::world_read ( in, walker.one, in.types.nav_agent_2d ), sizeof ( agent ) );
		walker.at = drawing_place ( in, walker.one ).position;
		walker.began = walker.at;
		tilewalking_path ( in, walker.one, walker.path );

		int32_t ground = tilewalking_ground_of ( in, agent, grounds );

		if ( !agent.going || ground < 0 ) {

			agent.state = agent.going ? lathe::NAV_AGENT_BLOCKED : lathe::NAV_AGENT_IDLE;
			agent.velocity = lathe::vector2 ( );

			continue;

		}

		bool stale = !stock::bytes_equal ( &agent.target, &agent.planned, sizeof ( agent.target ) );

		walker.placed = true;

		if ( agent.state == lathe::NAV_AGENT_IDLE || stale || agent.seen != grounds [ ground ].version )
			tilewalking_plan ( grounds [ ground ], search, walker );

		if ( agent.state == lathe::NAV_AGENT_MOVING )
			tilewalking_walk ( walker, step );

	}

	for ( tilewalking_walker& walker : walkers )
		tilewalking_write ( in, walker );

}

int32_t play::tilewalking_ground_of ( const world::world& in, const lathe::nav_agent_2d& agent, stock::list < tilewalking_ground >& grounds ) {

	world::entity named;

	stock::bytes_copy ( &named, &agent.map, sizeof ( named ) );

	if ( named.valid ( ) )
		return tilewalking_ground_add ( in, named, grounds );

	stock::list < world::entity > maps;

	navigating_sorted ( const_cast < world::world& > ( in ), in.types.tile_map_2d, maps );

	for ( world::entity one : maps ) {

		tiling_map map;

		if ( tiling_read ( in, one, map ) && map.solid )
			return tilewalking_ground_add ( in, one, grounds );

	}

	return -1;

}

int32_t play::tilewalking_ground_add ( const world::world& in, world::entity one, stock::list < tilewalking_ground >& grounds ) {

	for ( int32_t i = 0; i < grounds.count ( ); i++ )
		if ( grounds [ i ].one == one )
			return grounds [ i ].usable ? i : -1;

	tilewalking_ground made;

	made.one = one;
	made.usable = world::world_has ( in, one, in.types.tile_map_2d ) && tiling_read ( in, one, made.map ) && static_cast < int64_t > ( made.map.width ) * made.map.height <= TILEWALKING_CELLS_MOST;

	if ( made.usable ) {

		made.rules = tiling_rules ( made.map );
		made.placed = drawing_place ( in, one );
		made.version = tilewalking_version ( made );

	}

	grounds.push ( made );

	return made.usable ? grounds.count ( ) - 1 : -1;

}

uint64_t play::tilewalking_version ( const tilewalking_ground& ground ) {

	const tiling_map& map = ground.map;
	const uint32_t shape [ 7 ] = { map.grid, map.width, map.height, map.stored_width, map.stored_height, map.solid ? 1u : 0u, ground.rules ? tilework_version ( ) : 0u };
	uint64_t hash = stock::hash_bytes ( shape, sizeof ( shape ) );

	hash = stock::hash_bytes ( map.cell, sizeof ( map.cell ), hash );
	hash = stock::hash_bytes ( &ground.placed.position, sizeof ( ground.placed.position ), hash );
	hash = stock::hash_bytes ( &ground.placed.rotation, sizeof ( ground.placed.rotation ), hash );
	hash = stock::hash_bytes ( &ground.placed.scale, sizeof ( ground.placed.scale ), hash );

	return map.cells ? stock::hash_bytes ( map.cells, static_cast < int64_t > ( map.stored_width ) * map.stored_height * 2, hash ) : hash;

}

bool play::tilewalking_open ( const tilewalking_ground& ground, int32_t x, int32_t y ) {

	const tiling_map& map = ground.map;

	if ( x < 0 || y < 0 || x >= static_cast < int32_t > ( map.width ) || y >= static_cast < int32_t > ( map.height ) )
		return false;

	uint32_t tile = tiling_at ( map, x, y );

	if ( !map.solid )
		return tile != 0;

	return tile == 0 || ( ground.rules && tilework_of ( *ground.rules, tile ).open );

}

int32_t play::tilewalking_guess ( const tiling_map& map, bool diagonal, int32_t from, int32_t to ) {

	int32_t across = static_cast < int32_t > ( map.width );
	int32_t ax = from % across;
	int32_t ay = from / across;
	int32_t bx = to % across;
	int32_t by = to / across;

	if ( tiling_hex ( map ) ) {

		bool rows = map.grid == lathe::GRID_2D_HEX_ROWS;
		int32_t q = rows ? ( bx - ( by - ( by & 1 ) ) / 2 ) - ( ax - ( ay - ( ay & 1 ) ) / 2 ) : bx - ax;
		int32_t r = rows ? by - ay : ( by - ( bx - ( bx & 1 ) ) / 2 ) - ( ay - ( ax - ( ax & 1 ) ) / 2 );

		return TILEWALKING_SIDE * stock::max ( stock::max ( stock::abs ( q ), stock::abs ( r ) ), stock::abs ( q + r ) );

	}

	int32_t wide = stock::abs ( bx - ax );
	int32_t high = stock::abs ( by - ay );
	int32_t both = diagonal ? stock::min ( wide, high ) : 0;

	return TILEWALKING_SIDE * ( wide + high - both * 2 ) + TILEWALKING_CORNER * both;

}

bool play::tilewalking_before ( const tilewalking_spot& a, const tilewalking_spot& b ) {

	return a.cost != b.cost ? a.cost < b.cost : a.cell < b.cell;

}

void play::tilewalking_push ( stock::list < tilewalking_spot >& heap, tilewalking_spot made ) {

	int32_t at = heap.count ( );

	heap.push ( made );

	while ( at > 0 && tilewalking_before ( made, heap [ ( at - 1 ) / 2 ] ) ) {

		heap [ at ] = heap [ ( at - 1 ) / 2 ];
		at = ( at - 1 ) / 2;

	}

	heap [ at ] = made;

}

play::tilewalking_spot play::tilewalking_pop ( stock::list < tilewalking_spot >& heap ) {

	tilewalking_spot first = heap [ 0 ];
	tilewalking_spot last = heap.back ( );
	int32_t at = 0;

	heap.pop ( );

	if ( heap.empty ( ) )
		return first;

	for ( int32_t next = 1; next < heap.count ( ); next = at * 2 + 1 ) {

		if ( next + 1 < heap.count ( ) && tilewalking_before ( heap [ next + 1 ], heap [ next ] ) )
			next++;

		if ( !tilewalking_before ( heap [ next ], last ) )
			break;

		heap [ at ] = heap [ next ];
		at = next;

	}

	heap [ at ] = last;

	return first;

}

bool play::tilewalking_find ( const tilewalking_ground& ground, bool diagonal, int32_t from, int32_t to, tilewalking_search& search ) {

	const tiling_map& map = ground.map;
	int32_t across = static_cast < int32_t > ( map.width );
	int32_t nearest = from;
	int32_t nearest_guess = tilewalking_guess ( map, diagonal, from, to );

	search.heap.clear ( );
	search.cells.clear ( );
	search.best.fill ( across * static_cast < int32_t > ( map.height ), -1 );
	search.from.fill ( across * static_cast < int32_t > ( map.height ), -1 );
	search.best [ from ] = 0;
	tilewalking_push ( search.heap, tilewalking_spot { nearest_guess, from } );

	while ( !search.heap.empty ( ) && nearest != to ) {

		tilewalking_spot spot = tilewalking_pop ( search.heap );
		int32_t guess = tilewalking_guess ( map, diagonal, spot.cell, to );
		int32_t walked = search.best [ spot.cell ];

		if ( spot.cost > walked + guess )
			continue;

		if ( guess < nearest_guess ) {

			nearest = spot.cell;
			nearest_guess = guess;

		}

		for ( int32_t i = 0; i < 9; i++ ) {

			int32_t x = spot.cell % across;
			int32_t y = spot.cell / across;
			int32_t was_x = x;
			int32_t was_y = y;

			if ( !tiling_neighbor ( map, i / 3, i % 3, x, y ) || ( x == was_x && y == was_y ) || !tilewalking_open ( ground, x, y ) )
				continue;

			bool corner = !tiling_hex ( map ) && x != was_x && y != was_y;

			if ( corner && ( !diagonal || !tilewalking_open ( ground, x, was_y ) || !tilewalking_open ( ground, was_x, y ) ) )
				continue;

			int32_t cell = y * across + x;
			int32_t cost = walked + ( corner ? TILEWALKING_CORNER : TILEWALKING_SIDE );

			if ( search.best [ cell ] >= 0 && search.best [ cell ] <= cost )
				continue;

			search.best [ cell ] = cost;
			search.from [ cell ] = spot.cell;
			tilewalking_push ( search.heap, tilewalking_spot { cost + tilewalking_guess ( map, diagonal, cell, to ), cell } );

		}

	}

	for ( int32_t cell = nearest; cell >= 0; cell = search.from [ cell ] )
		search.cells.push ( cell );

	return nearest == to;

}

bool play::tilewalking_cell ( const tilewalking_ground& ground, double x, double y, int32_t& cell ) {

	int32_t column = 0;
	int32_t row = 0;

	if ( !tiling_cell_of ( ground.map, ground.placed, x, y, column, row ) )
		return false;

	cell = row * static_cast < int32_t > ( ground.map.width ) + column;

	return true;

}

void play::tilewalking_plan ( const tilewalking_ground& ground, tilewalking_search& search, tilewalking_walker& walker ) {

	lathe::nav_agent_2d& agent = walker.agent;
	int32_t across = static_cast < int32_t > ( ground.map.width );
	int32_t from = 0;
	int32_t to = 0;

	agent.planned = agent.target;
	agent.seen = ground.version;
	agent.corner = 0;
	agent.state = lathe::NAV_AGENT_BLOCKED;
	walker.path.clear ( );
	walker.path_changed = true;

	if ( !tilewalking_cell ( ground, walker.at.x, walker.at.y, from ) || !tilewalking_cell ( ground, agent.target.x, agent.target.y, to ) ) {

		agent.velocity = lathe::vector2 ( );

		return;

	}

	bool reached = tilewalking_find ( ground, agent.diagonal, from, to, search ) && tilewalking_open ( ground, to % across, to / across );

	for ( int32_t i = search.cells.count ( ) - 2; i >= ( reached ? 1 : 0 ); i-- ) {

		double x = 0.0;
		double y = 0.0;

		tiling_cell_center ( ground.map, ground.placed, search.cells [ i ] % across, search.cells [ i ] / across, x, y );
		walker.path.push ( stock::vector2 { static_cast < float > ( x ), static_cast < float > ( y ) } );

	}

	if ( reached )
		walker.path.push ( stock::vector2 { agent.target.x, agent.target.y } );

	agent.state = walker.path.empty ( ) ? lathe::NAV_AGENT_BLOCKED : lathe::NAV_AGENT_MOVING;

}

bool play::tilewalking_reaches ( const tilewalking_walker& walker ) {

	return !walker.path.empty ( ) && stock::bytes_equal ( &walker.path.back ( ), &walker.agent.planned, 8 );

}

float play::tilewalking_left ( const tilewalking_walker& walker ) {

	stock::vector2 from = { static_cast < float > ( walker.at.x ), static_cast < float > ( walker.at.y ) };
	float left = 0.0f;

	for ( int32_t i = stock::max ( walker.agent.corner, 0 ); i < walker.path.count ( ); i++ ) {

		left += stock::length ( walker.path [ i ] - from );
		from = walker.path [ i ];

	}

	return left;

}

void play::tilewalking_walk ( tilewalking_walker& walker, float step ) {

	lathe::nav_agent_2d& agent = walker.agent;
	bool reaches = tilewalking_reaches ( walker );
	float stopping = reaches && stock::is_finite ( agent.stopping ) ? stock::max ( agent.stopping, 0.0f ) : 0.0f;
	float speed = stock::is_finite ( agent.speed ) ? stock::max ( agent.speed, 0.0f ) : 0.0f;
	float push = stock::is_finite ( agent.acceleration ) ? stock::max ( agent.acceleration, 0.0f ) : 0.0f;
	float left = tilewalking_left ( walker ) - stopping;
	stock::vector2 moving = { agent.velocity.x, agent.velocity.y };
	float now = stock::is_finite ( stock::dot ( moving, moving ) ) ? stock::length ( moving ) : 0.0f;

	if ( push > 0.0f )
		now = stock::max ( stock::clamp ( stock::min ( speed, stock::sqrt ( 2.0f * push * stock::max ( left, 0.0f ) ) ), now - push * step, now + push * step ), 0.0f );
	else
		now = speed;

	float budget = stock::min ( now * step, stock::max ( left, 0.0f ) );
	stock::vector2 way;

	while ( budget > 0.0f && agent.corner < walker.path.count ( ) ) {

		stock::vector2 gap = walker.path [ agent.corner ] - stock::vector2 { static_cast < float > ( walker.at.x ), static_cast < float > ( walker.at.y ) };
		float apart = stock::length ( gap );

		if ( apart > budget ) {

			way = gap * ( 1.0f / apart );
			walker.at.x += static_cast < double > ( way.x * budget );
			walker.at.y += static_cast < double > ( way.y * budget );

			break;

		}

		if ( apart > 0.0f )
			way = gap * ( 1.0f / apart );

		walker.at.x = static_cast < double > ( walker.path [ agent.corner ].x );
		walker.at.y = static_cast < double > ( walker.path [ agent.corner ].y );
		budget -= apart;
		agent.corner++;

	}

	agent.velocity = lathe::vector2 { way.x * now, way.y * now };

	if ( tilewalking_left ( walker ) - stopping > TILEWALKING_CLOSE )
		return;

	agent.state = reaches ? lathe::NAV_AGENT_ARRIVED : lathe::NAV_AGENT_BLOCKED;
	agent.velocity = lathe::vector2 ( );

}

void play::tilewalking_write ( world::world& in, tilewalking_walker& walker ) {

	lathe::nav_agent_2d& agent = walker.agent;

	if ( walker.path_changed ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, &agent.path, 8 );
		world::store_put ( in.data, handle, walker.path.data ( ), walker.path.count ( ) * 8 );
		stock::bytes_copy ( &agent.path, &handle, 8 );

	}

	uint8_t* cell = world::world_write ( in, walker.one, in.types.nav_agent_2d );

	if ( cell )
		stock::bytes_copy ( cell, &agent, sizeof ( agent ) );

	if ( !walker.placed || ( walker.at.x == walker.began.x && walker.at.y == walker.began.y ) )
		return;

	float away_x = static_cast < float > ( walker.at.x - walker.began.x );
	float away_y = static_cast < float > ( walker.at.y - walker.began.y );
	bool turning = agent.face && agent.velocity.x * agent.velocity.x + agent.velocity.y * agent.velocity.y > TILEWALKING_TURN_LEAST * TILEWALKING_TURN_LEAST;
	float half = 0.5f * stock::atan2 ( away_y, away_x );
	stock::quaternion turn = { 0.0f, 0.0f, stock::sin ( half ), stock::cos ( half ) };

	navigating_place ( in, walker.one, walker.at, turning ? &turn : nullptr );

}

bool play::tilewalking_lines ( const world::world& in, world::entity agent, stock::list < stock::vector3d >& out ) {

	lathe::nav_agent_2d read;
	stock::list < stock::vector2 > path;

	out.clear ( );

	if ( !tilewalking_path ( in, agent, path ) )
		return false;

	stock::bytes_copy ( &read, world::world_read ( in, agent, in.types.nav_agent_2d ), sizeof ( read ) );

	stock::vector3d from = drawing_place ( in, agent ).position;

	for ( int32_t i = stock::max ( read.corner, 0 ); i < path.count ( ); i++ ) {

		stock::vector3d to = { static_cast < double > ( path [ i ].x ), static_cast < double > ( path [ i ].y ), from.z };

		out.push ( from );
		out.push ( to );
		from = to;

	}

	return !out.empty ( );

}

bool play::tilewalking_path ( const world::world& in, world::entity agent, stock::list < stock::vector2 >& out ) {

	lathe::nav_agent_2d read;
	world::store_handle handle;

	out.clear ( );

	if ( in.types.nav_agent_2d < 0 || !world::world_has ( in, agent, in.types.nav_agent_2d ) )
		return false;

	stock::bytes_copy ( &read, world::world_read ( in, agent, in.types.nav_agent_2d ), sizeof ( read ) );
	stock::bytes_copy ( &handle, &read.path, 8 );

	const uint8_t* bytes = world::store_bytes ( in.data, handle );
	int32_t count = bytes ? world::store_size ( in.data, handle ) / 8 : 0;

	out.resize ( count );

	if ( count > 0 )
		stock::bytes_copy ( out.data ( ), bytes, count * 8 );

	return count > 0;

}