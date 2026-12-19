#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool animation::bones_is ( const world::world& in, world::entity one ) {

	return in.types.bone_2d >= 0 && world::world_has ( in, one, in.types.bone_2d );

}

bool animation::bones_read ( const world::world& in, world::entity one, bone_shape& out ) {

	const uint8_t* cell = in.types.bone_2d >= 0 ? world::world_read ( in, one, in.types.bone_2d ) : nullptr;

	out = bone_shape ( );

	if ( !cell )
		return false;

	stock::bytes_copy ( &out.length, cell, 4 );
	stock::bytes_copy ( out.rest_position, cell + 4, 8 );
	stock::bytes_copy ( &out.rest_angle, cell + 12, 4 );
	stock::bytes_copy ( out.rest_scale, cell + 16, 8 );

	return true;

}

animation::affine_2d animation::bones_place ( const world::world& in, world::entity one ) {

	return affine_placed ( world::transforms_world ( in, one ) );

}

void animation::bones_tip ( const world::world& in, world::entity one, double& x, double& y ) {

	bone_shape shape;

	bones_read ( in, one, shape );
	affine_point ( bones_place ( in, one ), static_cast < double > ( shape.length ), 0.0, x, y );

}

world::entity animation::bones_parent ( const world::world& in, world::entity one ) {

	world::entity at = world::hierarchy_parent ( in, one );

	for ( int32_t steps = 0; at.valid ( ) && steps < BONES_DEPTH; steps++ ) {

		if ( bones_is ( in, at ) )
			return at;

		at = world::hierarchy_parent ( in, at );

	}

	return world::entity ( );

}

void animation::bones_under ( const world::world& in, world::entity root, stock::list < world::entity >& out ) {

	stock::list < world::entity > waiting;
	stock::list < int32_t > depths;

	out.clear ( );

	if ( !world::entities_alive ( in.entities, root ) )
		return;

	waiting.push ( root );
	depths.push ( 0 );

	while ( !waiting.empty ( ) ) {

		world::entity at = waiting.back ( );
		int32_t depth = depths.back ( );

		waiting.pop ( );
		depths.pop ( );

		if ( bones_is ( in, at ) )
			out.push ( at );

		if ( depth >= BONES_DEPTH )
			continue;

		const world::entity* children = nullptr;
		int32_t count = world::hierarchy_children ( in, at, children );

		for ( int32_t i = count - 1; i >= 0; i-- ) {

			if ( !world::entities_alive ( in.entities, children [ i ] ) || world::hierarchy_parent ( in, children [ i ] ) != at )
				continue;

			waiting.push ( children [ i ] );
			depths.push ( depth + 1 );

		}

	}

}

bool animation::bones_rest ( world::world& in, world::entity one ) {

	bone_shape shape;

	if ( !bones_read ( in, one, shape ) )
		return false;

	return channels_set ( in, one, CHANNELS_X, shape.rest_position [ 0 ] ) && channels_set ( in, one, CHANNELS_Y, shape.rest_position [ 1 ] ) && channels_set ( in, one, CHANNELS_ANGLE, shape.rest_angle ) && channels_set ( in, one, CHANNELS_SCALE_X, shape.rest_scale [ 0 ] ) && channels_set ( in, one, CHANNELS_SCALE_Y, shape.rest_scale [ 1 ] );

}

bool animation::bones_rest_take ( world::world& in, world::entity one ) {

	uint8_t* cell = in.types.bone_2d >= 0 ? world::world_write ( in, one, in.types.bone_2d ) : nullptr;
	float values [ 5 ] = { };

	if ( !cell )
		return false;

	for ( uint32_t c = 0; c < 5; c++ )
		channels_get ( in, one, CHANNELS_X + c, values [ c ] );

	stock::bytes_copy ( cell + 4, values, 12 );
	stock::bytes_copy ( cell + 16, values + 3, 8 );

	return true;

}

float animation::bones_aim ( const world::world& in, world::entity one, double local_x, double local_y, double toward_x, double toward_y ) {

	affine_2d place = bones_place ( in, one );
	float across = 0.0f;
	float up = 0.0f;
	float angle = 0.0f;

	channels_get ( in, one, CHANNELS_ANGLE, angle );
	affine_relative ( place, static_cast < float > ( local_x ), static_cast < float > ( local_y ), across, up );

	if ( across == 0.0f && up == 0.0f )
		return angle;

	double dx = toward_x - place.x;
	double dy = toward_y - place.y;

	if ( dx == 0.0 && dy == 0.0 )
		return angle;

	float now = stock::atan2 ( up, across );
	float wanted = static_cast < float > ( stock::atan2 ( dy, dx ) );

	return angle + affine_wrap ( wanted - now );

}

float animation::bones_distance ( double px, double py, double ax, double ay, double bx, double by ) {

	double dx = bx - ax;
	double dy = by - ay;
	double span = dx * dx + dy * dy;
	double share = span > 0.0 ? ( ( px - ax ) * dx + ( py - ay ) * dy ) / span : 0.0;

	share = stock::clamp ( share, 0.0, 1.0 );

	double ex = px - ( ax + dx * share );
	double ey = py - ( ay + dy * share );

	return static_cast < float > ( stock::sqrt ( ex * ex + ey * ey ) );

}