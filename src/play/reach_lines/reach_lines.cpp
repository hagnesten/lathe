#include "play/reach_lines/reach_lines.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "sdk/lathe/lathe.h"
#include "world/cells/cells.h"

bool play::reach_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out ) {

	lathe::net_ahead rule;

	out.clear ( );

	if ( !world::cells_read ( in, one, in.types.net_ahead, rule ) || flat != world::world_has ( in, one, in.types.position_2d ) || !( rule.reach > 0.0f ) )
		return false;

	stock::vector3d origin = drawing_place ( in, one ).position;

	if ( flat )
		origin.z = 0.0;

	for ( int32_t axis = flat ? 2 : 0; axis < 3; axis++ )
		bodies_ring ( physics::pose ( ), { }, rule.reach, axis, origin, out );

	return true;

}