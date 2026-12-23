#include "play/heights/heights.h"
#include "play/attaching/attaching.h"
#include "play/forming/forming.h"
#include "sdk/lathe/lathe.h"
#include "world/cells/cells.h"
#include "world/links/transforms/transforms.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

stock::text play::heights_wrong ( const world::world& in, world::entity one ) {

	lathe::collider_3d collider;
	physics::space scratch;
	physics::shape made;
	stock::text why;

	if ( !world::cells_read ( in, one, in.types.collider_3d, collider ) || collider.shape != lathe::COLLIDER_HEIGHTS )
		return stock::text ( "Not used: the collider's shape is not heights" );

	heights_shape ( in, one, world::transforms_world ( in, one ).scale, scratch, made, why );

	return why;

}

bool play::heights_still ( const world::world& in, world::entity one ) {

	const uint8_t* rigid = attaching_rigid ( in, one, false );
	uint32_t kind = lathe::BODY_STATIC;

	if ( rigid )
		stock::bytes_copy ( &kind, rigid, 4 );

	return kind != lathe::BODY_DYNAMIC;

}

uint64_t play::heights_hash ( const world::world& in, world::entity one ) {

	lathe::heights_3d wanted;
	bool still = heights_still ( in, one );

	world::cells_read ( in, one, in.types.heights_3d, wanted );

	return stock::hash_bytes ( &wanted.size, 12, stock::hash_bytes ( &still, 1, forming_relief_hash ( world::cells_text ( in, wanted.picture ) ) ) );

}

bool play::heights_shape ( const world::world& in, world::entity one, stock::vector3 scale, physics::space& into, physics::shape& out, stock::text& why ) {

	lathe::heights_3d wanted;
	lathe::collider_3d collider;
	forming_form form;

	if ( !world::cells_read ( in, one, in.types.heights_3d, wanted ) || !world::cells_read ( in, one, in.types.collider_3d, collider ) )
		return false;

	if ( !heights_still ( in, one ) ) {

		why = "Heights need a still or kinematic body";

		return false;

	}

	stock::vector3 size = stock::abs ( stock::vector3 { wanted.size.x, wanted.size.y, wanted.size.z } * scale );

	if ( !forming_find_heights ( world::cells_text ( in, wanted.picture ), size, form ) ) {

		why = form.problem;

		return false;

	}

	out.friction = collider.friction;
	out.restitution = collider.bounce;
	out.layer = collider.layer;
	out.sensor = collider.sensor;
	physics::space_keep_mesh ( into, form.ground, out );
	out.offset.position = stock::vector3 { 0.0f, out.offset.position.y, 0.0f } + stock::vector3 { collider.center.x, collider.center.y, collider.center.z } * scale;

	return true;

}

void play::heights_lines ( const physics::mesh& ground, stock::list < stock::vector3 >& out ) {

	const int32_t sides [ 2 ] = { ground.field.columns, ground.field.rows };

	auto open = [ & ] ( int32_t across, int32_t line, int32_t along ) {

		for ( int32_t side = stock::max ( line - 1, 0 ); side < stock::min ( line + 1, sides [ across ] ); side++ )
			if ( !physics::meshes_hole ( ground, ( across == 0 ? along * sides [ 0 ] + side : side * sides [ 0 ] + along ) * 2 ) )
				return false;

		return true;

	};

	for ( int32_t across = 0; across < 2; across++ ) {

		int32_t apart = ( sides [ across ] + HEIGHTS_LINES - 1 ) / HEIGHTS_LINES;
		int32_t along = ( sides [ 1 - across ] + HEIGHTS_LINES * 4 - 1 ) / ( HEIGHTS_LINES * 4 );

		for ( int32_t line = 0; line < sides [ across ] + apart; line += apart ) {

			int32_t at = stock::min ( line, sides [ across ] );

			auto point = [ & ] ( int32_t step ) {

				int32_t to = stock::min ( step, sides [ 1 - across ] );

				return physics::fields_point ( ground, across == 0 ? to * ( sides [ 0 ] + 1 ) + at : at * ( sides [ 0 ] + 1 ) + to );

			};

			for ( int32_t step = 0; step < sides [ 1 - across ]; step += along ) {

				if ( open ( across, at, step ) )
					continue;

				out.push ( point ( step ) );
				out.push ( point ( step + along ) );

			}

		}

	}

}