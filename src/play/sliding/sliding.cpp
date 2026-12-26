#include "play/sliding/sliding.h"
#include "play/depths/depths.h"
#include "play/drawing/drawing.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "stock/math/quaternions/quaternions.h"

void play::sliding_update ( sliding_state& state, world::world& in, double x, double y, uint64_t since ) {

	world::query_walk walk;
	world::query_chunk chunk;
	int32_t count = 0;

	while ( world::query_each ( in, in.types.parallax_2d, walk, chunk ) )
		count += chunk.count;

	state.anew = count != state.count || ( count > 0 && depths_touched ( in, in.types.parallax_2d, since ) );
	state.moved = state.anew || x != state.x || y != state.y;
	state.count = count;
	state.x = x;
	state.y = y;

}

bool play::sliding_of ( const world::world& in, world::entity one, double x, double y, double* out ) {

	lathe::parallax_2d read;
	double share_x = 1.0;
	double share_y = 1.0;
	double from_x = 0.0;
	double from_y = 0.0;
	bool any = false;

	for ( world::entity at = one; at.valid ( ); at = world::hierarchy_parent ( in, at ) ) {

		if ( !world::cells_read ( in, at, in.types.parallax_2d, read ) )
			continue;

		share_x *= read.share.x;
		share_y *= read.share.y;

		if ( any )
			continue;

		world::placed_transform placed = drawing_place ( in, at );
		stock::vector3 away = stock::rotate ( placed.rotation, stock::vector3 { read.from.x * placed.scale.x, read.from.y * placed.scale.y, 0.0f } );

		from_x = placed.position.x + away.x;
		from_y = placed.position.y + away.y;
		any = true;

	}

	out [ 0 ] = any ? ( x - from_x ) * ( 1.0 - share_x ) : 0.0;
	out [ 1 ] = any ? ( y - from_y ) * ( 1.0 - share_y ) : 0.0;

	return any;

}