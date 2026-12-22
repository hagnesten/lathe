#include "play/vehicle_lines/vehicle_lines.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/vehicles/vehicles.h"
#include "sdk/lathe/lathe.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/memory/bytes/bytes.h"

bool play::vehicle_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	stock::list < world::entity > wheels;

	out.clear ( );

	if ( world::world_has ( in, one, in.types.vehicle_wheel ) )
		vehicle_lines_wheel ( in, one, out );

	if ( world::world_has ( in, one, in.types.vehicle ) )
		vehicles_wheels ( in, one, wheels );

	for ( world::entity wheel : wheels )
		vehicle_lines_wheel ( in, wheel, out );

	return !out.empty ( );

}

void play::vehicle_lines_wheel ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	lathe::vehicle_wheel what;
	world::placed_transform placed = drawing_place ( in, one );
	physics::pose axle;
	physics::pose car;

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.vehicle_wheel ), sizeof ( what ) );
	axle.rotation = stock::normalize ( placed.rotation );
	car.rotation = stock::normalize ( drawing_place ( in, world::hierarchy_parent ( in, one ) ).rotation );

	for ( float side = -0.5f; side < 1.0f; side += 1.0f )
		bodies_ring ( axle, { what.width * side, 0.0f, 0.0f }, what.radius, 0, placed.position, out );

	bodies_segment ( axle, { what.width * -0.5f, 0.0f, 0.0f }, { what.width * 0.5f, 0.0f, 0.0f }, placed.position, out );
	bodies_segment ( car, { 0.0f, what.up - what.lift, 0.0f }, { 0.0f, -what.down - what.lift, 0.0f }, placed.position, out );

	if ( what.touching )
		bodies_segment ( car, { }, { 0.0f, what.load * VEHICLE_LINES_LOAD, 0.0f }, { what.point.x, what.point.y, what.point.z }, out );

}