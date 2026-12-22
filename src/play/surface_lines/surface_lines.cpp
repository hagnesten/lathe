#include "play/surface_lines/surface_lines.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/surfacing/surfacing.h"
#include "play/zone_lines/zone_lines.h"

bool play::surface_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out ) {

	physics::surface skin;
	physics::space scratch;
	physics::shape form;
	physics::pose at;
	bool solid = world::world_has ( in, one, flat ? in.types.collider_2d : in.types.collider_3d );

	out.clear ( );
	surfacing_skin ( in, one, flat, skin );

	world::placed_transform placed = drawing_place ( in, one );
	stock::vector3 top;

	at.rotation = stock::normalize ( placed.rotation );

	if ( flat )
		placed.position.z = 0.0;

	if ( solid && ( flat ? bodies_shape_2d ( world::world_read ( in, one, in.types.collider_2d ), placed.scale, form ) : bodies_shape_of ( in, one, placed.scale, scratch, form ) ) ) {

		physics::bounds box = physics::shapes_bounds ( form, physics::space_hull_of ( scratch, form ), physics::pose ( ) );

		top = { ( box.least.x + box.most.x ) * 0.5f, box.most.y, ( box.least.z + box.most.z ) * 0.5f };

	}

	zone_lines_arrow ( at, top, skin.run, flat, placed.position, out );
	zone_lines_arrow ( at, top, skin.open, flat, placed.position, out );

	if ( stock::length_squared ( skin.turn ) > 0.0f )
		bodies_ring ( at, flat ? stock::vector3 ( ) : stock::vector3 { 0.0f, top.y, 0.0f }, SURFACE_LINES_RING, flat ? 2 : 1, placed.position, out );

	return !out.empty ( );

}