#include "play/surfacing/surfacing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void play::surfacing_skin ( const world::world& in, world::entity one, bool flat, physics::surface& out ) {

	const uint8_t* belt = world::world_read ( in, one, flat ? in.types.conveyor_2d : in.types.conveyor_3d );
	const uint8_t* side = world::world_read ( in, one, flat ? in.types.one_way_2d : in.types.one_way_3d );

	out = physics::surface ( );

	if ( belt && flat ) {

		lathe::conveyor_2d what;

		stock::bytes_copy ( &what, belt, sizeof ( what ) );
		out.run = { what.speed.x, what.speed.y, 0.0f };
		out.turn = { 0.0f, 0.0f, stock::radians ( what.turn ) };

	} else if ( belt ) {

		lathe::conveyor_3d what;

		stock::bytes_copy ( &what, belt, sizeof ( what ) );
		out.run = { what.speed.x, what.speed.y, what.speed.z };
		out.turn = { 0.0f, stock::radians ( what.turn ), 0.0f };

	}

	if ( !side )
		return;

	lathe::one_way_3d what;

	if ( flat ) {

		lathe::one_way_2d plain;

		stock::bytes_copy ( &plain, side, sizeof ( plain ) );
		what.open = { plain.open.x, plain.open.y, 0.0f };
		what.spread = plain.spread;

	} else {

		stock::bytes_copy ( &what, side, sizeof ( what ) );

	}

	out.open = stock::normalize ( stock::vector3 { what.open.x, what.open.y, what.open.z } );
	out.lean = stock::cos ( stock::radians ( stock::clamp ( what.spread, 0.0f, 89.0f ) ) );

}

uint64_t play::surfacing_hash ( const world::world& in, world::entity one, bool flat ) {

	physics::surface skin;

	surfacing_skin ( in, one, flat, skin );

	return stock::hash_bytes ( &skin, sizeof ( skin ) );

}