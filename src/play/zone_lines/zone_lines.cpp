#include "play/zone_lines/zone_lines.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/zoning/zoning.h"
#include "stock/math/scalar/scalar.h"

bool play::zone_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out ) {

	physics::zone what;
	physics::pose at;

	out.clear ( );

	if ( !world::world_has ( in, one, flat ? in.types.force_zone_2d : in.types.force_zone_3d ) )
		return false;

	world::placed_transform placed = drawing_place ( in, one );
	stock::vector3d origin = placed.position;
	physics::bounds box = { { -ZONE_LINES_OPEN, 0.0f, -ZONE_LINES_OPEN }, { ZONE_LINES_OPEN, 0.0f, ZONE_LINES_OPEN } };

	zoning_settings ( in, one, flat, what );
	at.rotation = stock::normalize ( placed.rotation );

	if ( flat )
		origin.z = 0.0;

	if ( world::world_has ( in, one, flat ? in.types.collider_2d : in.types.collider_3d ) ) {

		physics::space scratch;
		physics::shape form;
		bool fine = flat ? bodies_shape_2d ( world::world_read ( in, one, in.types.collider_2d ), placed.scale, form ) : bodies_shape_of ( in, one, placed.scale, scratch, form );

		if ( fine )
			box = physics::shapes_bounds ( form, physics::space_hull_of ( scratch, form ), physics::pose ( ) );

	}

	if ( what.kind == physics::zone_kind::PUSH )
		zone_lines_arrow ( at, { }, what.push, flat, origin, out );

	if ( what.kind == physics::zone_kind::WATER )
		zone_lines_level ( at, box, flat, origin, out );

	for ( int32_t axis = flat ? 2 : 0; axis < 3 && what.kind == physics::zone_kind::DRAW; axis++ )
		bodies_ring ( at, { }, what.near, axis, origin, out );

	stock::vector3 middle = ( box.least + box.most ) * 0.5f;

	if ( what.drag > 0.0f )
		zone_lines_arrow ( at, what.kind == physics::zone_kind::WATER ? stock::vector3 { middle.x, box.most.y, middle.z } : middle, what.flow, flat, origin, out );

	return !out.empty ( );

}

void play::zone_lines_arrow ( const physics::pose& at, stock::vector3 from, stock::vector3 way, bool flat, stock::vector3d origin, stock::list < stock::vector3d >& out ) {

	float length = stock::length ( way );
	stock::vector3 sides [ 2 ];

	if ( !( length > 0.0f ) )
		return;

	stock::vector3 along = way / length;
	stock::vector3 tip = from + along * ZONE_LINES_ARROW;

	physics::frames_tangents ( along, sides [ 0 ], sides [ 1 ] );

	if ( flat )
		sides [ 0 ] = { -along.y, along.x, 0.0f };

	bodies_segment ( at, from, tip, origin, out );

	for ( int32_t i = 0; i < ( flat ? 2 : 4 ); i++ )
		bodies_segment ( at, tip, tip - along * ZONE_LINES_HEAD + sides [ i / 2 ] * ( i % 2 == 0 ? ZONE_LINES_HEAD * 0.5f : ZONE_LINES_HEAD * -0.5f ), origin, out );

}

void play::zone_lines_level ( const physics::pose& at, const physics::bounds& box, bool flat, stock::vector3d origin, stock::list < stock::vector3d >& out ) {

	float top = box.most.y;

	if ( flat ) {

		bodies_segment ( at, { box.least.x, top, 0.0f }, { box.most.x, top, 0.0f }, origin, out );

		return;

	}

	for ( int32_t i = 0; i <= ZONE_LINES_CELLS; i++ ) {

		float part = static_cast < float > ( i ) / static_cast < float > ( ZONE_LINES_CELLS );
		float x = stock::lerp ( box.least.x, box.most.x, part );
		float z = stock::lerp ( box.least.z, box.most.z, part );

		bodies_segment ( at, { x, top, box.least.z }, { x, top, box.most.z }, origin, out );
		bodies_segment ( at, { box.least.x, top, z }, { box.most.x, top, z }, origin, out );

	}

}