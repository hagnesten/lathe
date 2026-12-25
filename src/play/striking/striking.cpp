#include "play/striking/striking.h"
#include "play/enclosing/enclosing.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::striking_read ( const world::world& in, const shared_space& of, stock::list < strike >& out ) {

	int32_t count = 0;
	const uint8_t* events = in.types.hit_3d >= 0 ? world::events_read ( in, in.types.hit_3d, count ) : nullptr;

	out.clear ( );

	for ( int32_t e = 0; events && e < count; e++ ) {

		lathe::hit_3d told;
		strike made;

		stock::bytes_copy ( &told, events + e * static_cast < int32_t > ( sizeof ( told ) ), sizeof ( told ) );
		stock::bytes_copy ( &made.who, &told.who, sizeof ( made.who ) );
		made.body = sharing_find ( of, made.who );

		if ( made.body == SPACE_NONE )
			continue;

		world::entity within = enclosing_of ( in, made.who );
		stock::vector3d point = enclosing_point_back ( in, within, stock::precise ( stock::vector3 { told.point.x, told.point.y, told.point.z } ) );

		made.block = of.space.bodies [ made.body ].block;
		made.point = stock::relative ( point, stock::precise ( made.block ) );
		made.impulse = enclosing_way_back ( in, within, { told.impulse.x, told.impulse.y, told.impulse.z } );
		out.push ( made );

	}

}

void play::striking_push ( const world::world& in, shared_space& of ) {

	stock::list < strike > strikes;

	striking_read ( in, of, strikes );

	for ( const strike& one : strikes ) {

		lathe::breakable_3d rule;
		float size = stock::length ( one.impulse );
		float share = 1.0f;

		if ( world::cells_read ( in, one.who, in.types.breakable_3d, rule ) && size > rule.strength )
			share = stock::max ( rule.strength, 0.0f ) / size;

		physics::space_impulse ( of.space, one.body, one.impulse * share, one.point );

	}

}