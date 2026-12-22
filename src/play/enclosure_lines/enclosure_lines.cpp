#include "play/enclosure_lines/enclosure_lines.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/zone_lines/zone_lines.h"
#include "world/cells/cells.h"

bool play::enclosure_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out ) {

	lathe::enclosure what;
	physics::space scratch;
	physics::shape form;
	physics::pose at;

	out.clear ( );

	if ( !world::cells_read ( in, one, in.types.enclosure, what ) || world::world_has ( in, one, in.types.position_2d ) != flat )
		return false;

	world::placed_transform placed = drawing_place ( in, one );
	stock::vector3 middle = stock::vector3 { what.center.x, what.center.y, flat ? 0.0f : what.center.z } * placed.scale;

	at.rotation = stock::normalize ( placed.rotation );

	stock::vector3d origin = stock::offset ( placed.position, stock::rotate ( at.rotation, middle ) );

	form.half = stock::vector3 { what.size.x, what.size.y, what.size.z } * placed.scale * 0.5f;
	form.flat = flat;

	if ( what.gathers )
		bodies_form_lines ( scratch, form, at, origin, out );

	zone_lines_arrow ( at, { }, enclosing_gravity ( in, flat, one ), flat, origin, out );

	return !out.empty ( );

}