#include "play/laying/laying.h"
#include "play/drawing/drawing.h"
#include "play/standing/standing.h"
#include "play/tiling/tiling.h"
#include "world/events/events.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

void play::laying_add ( world::schedule& plan, const world::type_registry* types, code::module_output* output ) {

	if ( world::schedule_find ( plan, LAYING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( LAYING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = laying_tick;
	made.module = -1;
	made.given = output;
	made.reads.push ( types->lay_2d );
	made.reads.push ( types->tile_object_2d );
	made.writes.push ( types->tile_map_2d );
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::laying_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	int32_t count = 0;
	const uint8_t* events = world::events_read ( in, in.types.lay_2d, count );
	stock::list < standing_patch > patches;

	for ( int32_t e = 0; e < count; e++ ) {

		lathe::lay_2d lay;
		world::entity map;

		stock::bytes_copy ( &lay, events + e * TYPES_LAY_2D_SIZE, TYPES_LAY_2D_SIZE );
		stock::bytes_copy ( &map, &lay.map, 8 );
		tiling_lay ( in, map, lay.x, lay.y, lay.width, lay.height, lay.tile );

		tiling_map read;

		if ( !tiling_read ( in, map, read ) || !read.placed )
			continue;

		standing_patch& made = patches.emplace ( );

		made.map = map;
		made.x = stock::max ( lay.x, 0 );
		made.y = stock::max ( lay.y, 0 );
		made.end_x = static_cast < int32_t > ( stock::min < int64_t > ( static_cast < int64_t > ( lay.x ) + lay.width, read.width ) );
		made.end_y = static_cast < int32_t > ( stock::min < int64_t > ( static_cast < int64_t > ( lay.y ) + lay.height, read.height ) );

	}

	standing_run ( context, patches );

}

uint32_t play::laying_tile_at ( const world::world& in, world::entity map, int32_t x, int32_t y ) {

	tiling_map read;

	return tiling_read ( in, map, read ) ? tiling_at ( read, x, y ) : 0u;

}

bool play::laying_tile_cell ( const world::world& in, world::entity map, const float* point, int32_t* cell ) {

	tiling_map read;

	return tiling_read ( in, map, read ) && tiling_cell_of ( read, drawing_place ( in, map ), point [ 0 ], point [ 1 ], cell [ 0 ], cell [ 1 ] );

}

bool play::laying_tile_middle ( const world::world& in, world::entity map, int32_t x, int32_t y, float* point ) {

	tiling_map read;
	double wx = 0.0;
	double wy = 0.0;

	if ( !tiling_read ( in, map, read ) )
		return false;

	tiling_cell_center ( read, drawing_place ( in, map ), x, y, wx, wy );
	point [ 0 ] = static_cast < float > ( wx );
	point [ 1 ] = static_cast < float > ( wy );

	return true;

}