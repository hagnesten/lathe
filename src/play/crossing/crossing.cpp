#include "play/crossing/crossing.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/jointing/jointing.h"
#include "play/moving/moving.h"
#include "play/sharing/sharing.h"
#include "play/striding/striding.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void play::crossing_add ( world::schedule& plan, const world::type_registry* types ) {

	world::system_record made;

	made.name = stock::text ( CROSSING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = crossing_tick;
	made.module = -1;
	made.before.push ( stock::text ( BODIES_SYSTEM ) );

	for ( int32_t i = 0; types && i < types->types.count ( ); i++ )
		made.writes.push ( i );

	world::schedule_add ( plan, made );

}

void play::crossing_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	stock::list < world::entity > found;
	bool sides [ 2 ] = { };

	moving_gather ( in, in.types.enclosure, found );

	for ( world::entity one : found ) {

		lathe::enclosure what;

		world::cells_read ( in, one, in.types.enclosure, what );

		if ( what.gathers )
			sides [ world::world_has ( in, one, in.types.position_2d ) ? 1 : 0 ] = true;

	}

	for ( int32_t flat = 0; flat < 2; flat++ )
		if ( sides [ flat ] )
			crossing_run ( in, flat == 1 );

}

void play::crossing_run ( world::world& in, bool flat ) {

	stock::list < crossing_side > sides;
	stock::list < world::entity > found;
	stock::list < world::entity > tied;
	stock::list < crossing_move > moves;

	crossing_sides ( in, flat, sides );
	crossing_gather ( in, flat, found );

	for ( world::entity one : found ) {

		world::entity within = enclosing_of ( in, one );
		crossing_move made;

		if ( world::hierarchy_parent ( in, one ) != within )
			continue;

		made.one = one;
		made.center = enclosing_place ( in, one ).position;
		made.from = crossing_side_of ( sides, within );
		made.to = crossing_where ( in, sides, one, made.from, made.center, flat );

		if ( made.to != made.from )
			moves.push ( made );

	}

	if ( moves.empty ( ) )
		return;

	crossing_tied ( in, flat, tied );

	{

		shared_reading shared ( in, flat );

		for ( crossing_move& move : moves ) {

			int32_t body = sharing_find ( shared.of, move.one );

			if ( body != SPACE_NONE )
				move.center = physics::frames_whole ( shared.of.space.bodies [ body ].center, shared.of.space.bodies [ body ].block );

		}

	}

	for ( const crossing_move& move : moves )
		if ( !tied.has ( move.one ) )
			crossing_go ( in, move, sides [ move.from ], sides [ move.to ] );

}

void play::crossing_sides ( world::world& in, bool flat, stock::list < crossing_side >& out ) {

	stock::list < world::entity > found;
	stock::list < enclosing_record > kept;

	out.clear ( );
	out.emplace ( ).scale = { 1.0f, 1.0f, 1.0f };
	moving_gather ( in, in.types.enclosure, found );
	enclosing_read ( in, flat, kept );

	shared_reading shared ( in, flat );

	for ( world::entity one : found ) {

		if ( world::world_has ( in, one, in.types.position_2d ) != flat )
			continue;

		world::placed_transform placed = drawing_place ( in, one );
		crossing_side& made = out.emplace ( );

		made.one = one;
		made.outer = enclosing_of ( in, one );
		made.place = { placed.position.x, placed.position.y, flat ? 0.0 : placed.position.z };
		made.turn = stock::normalize ( placed.rotation );
		made.scale = placed.scale;
		world::cells_read ( in, one, in.types.enclosure, made.what );

		for ( const enclosing_record& record : kept ) {

			if ( record.key != bodies_key ( one ) )
				continue;

			made.velocity = record.velocity;
			made.spin = record.spin;

			if ( crossing_pushed ( in, shared.of, one ) )
				continue;

			made.place = record.place;
			made.turn = stock::normalize ( record.turn );

		}

		enclosing_motion ( in, shared.of, one, made.velocity, made.spin );

	}

}

bool play::crossing_pushed ( const world::world& in, const shared_space& of, world::entity one ) {

	stock::vector3 velocity;
	stock::vector3 spin;

	for ( world::entity at = one; at.valid ( ); at = enclosing_of ( in, at ) )
		if ( enclosing_motion ( in, of, at, velocity, spin ) )
			return true;

	return false;

}

int32_t play::crossing_side_of ( const stock::list < crossing_side >& sides, world::entity one ) {

	for ( int32_t i = 1; one.valid ( ) && i < sides.count ( ); i++ )
		if ( sides [ i ].one == one )
			return i;

	return 0;

}

void play::crossing_gather ( const world::world& in, bool flat, stock::list < world::entity >& out ) {

	const int32_t types [ 3 ] = { flat ? in.types.rigid_body_2d : in.types.rigid_body_3d, in.types.walker, in.types.thrown };
	stock::list < world::entity > found;

	out.clear ( );

	for ( int32_t i = 0; i < 3; i++ ) {

		moving_gather ( in, types [ i ], found );

		for ( world::entity one : found ) {

			bool walks = world::world_has ( in, one, in.types.walker );
			bool flies = world::world_has ( in, one, in.types.thrown );
			uint32_t kind = lathe::BODY_DYNAMIC;
			uint8_t limp = 0;

			if ( i == 0 )
				stock::bytes_copy ( &kind, world::world_read ( in, one, types [ 0 ] ), 4 );

			if ( in.types.ragdoll_3d >= 0 && world::world_has ( in, one, in.types.ragdoll_3d ) )
				limp = world::world_read ( in, one, in.types.ragdoll_3d ) [ 1 ];

			if ( ( i == 0 && ( walks || flies ) ) || ( i == 2 && walks ) || kind != lathe::BODY_DYNAMIC || limp != 0 )
				continue;

			if ( world::world_has ( in, one, in.types.position_2d ) == flat )
				out.push ( one );

		}

	}

}

void play::crossing_tied ( const world::world& in, bool flat, stock::list < world::entity >& out ) {

	stock::list < world::entity > found;

	moving_gather ( in, flat ? in.types.joint_2d : in.types.joint_3d, found );

	for ( world::entity one : found ) {

		shared_joint link;

		jointing_read ( in, one, flat, link );
		out.push ( link.body );
		out.push ( link.to );

	}

	moving_gather ( in, flat ? in.types.rope_2d : in.types.rope_3d, found );

	for ( world::entity one : found ) {

		strand_settings how;

		strands_settings ( in, one, flat, how );
		out.push ( one );
		out.push ( how.to );

	}

}

bool play::crossing_inside ( const crossing_side& side, stock::vector3 point, bool flat, float slack ) {

	stock::vector3 half = stock::abs ( stock::vector3 { side.what.size.x, side.what.size.y, side.what.size.z } * side.scale ) * 0.5f;
	stock::vector3 apart = stock::abs ( point - stock::vector3 { side.what.center.x, side.what.center.y, side.what.center.z } * side.scale );

	return apart.x <= half.x + slack && apart.y <= half.y + slack && ( flat || apart.z <= half.z + slack );

}

int32_t play::crossing_where ( const world::world& in, const stock::list < crossing_side >& sides, world::entity one, int32_t from, stock::vector3d at, bool flat ) {

	const crossing_side& now = sides [ from ];

	if ( now.what.gathers && !crossing_inside ( now, stock::rough ( at ), flat, CROSSING_SLACK ) )
		return crossing_side_of ( sides, now.outer );

	stock::vector3d outside = stock::offset ( now.place, stock::rotate ( now.turn, stock::rough ( at ) ) );

	for ( int32_t i = 1; i < sides.count ( ); i++ ) {

		const crossing_side& side = sides [ i ];

		if ( !side.what.gathers || side.outer != now.one || side.one == one || world::hierarchy_descends ( in, side.one, one ) )
			continue;

		if ( crossing_inside ( side, stock::rotate ( stock::conjugate ( side.turn ), stock::relative ( from == 0 ? at : outside, side.place ) ), flat, 0.0f ) )
			return i;

	}

	return from;

}

void play::crossing_go ( world::world& in, const crossing_move& move, const crossing_side& from, const crossing_side& to ) {

	world::placed_transform placed = enclosing_place ( in, move.one );
	stock::quaternion turn = stock::normalize ( stock::conjugate ( to.turn ) * from.turn * placed.rotation );
	lathe::rigid_body_3d solid;
	lathe::rigid_body_2d plain;
	lathe::walker walker;
	lathe::thrown thrown;
	lathe::enclosure_event told;

	if ( world::cells_read ( in, move.one, in.types.rigid_body_3d, solid ) && solid.kind == lathe::BODY_DYNAMIC ) {

		stock::vector3 velocity = stock::rough ( crossing_velocity ( { solid.velocity.x, solid.velocity.y, solid.velocity.z }, move.center, from, to ) );
		stock::vector3 spin = crossing_way ( { solid.angular_velocity.x, solid.angular_velocity.y, solid.angular_velocity.z }, from, to ) + stock::rotate ( stock::conjugate ( to.turn ), from.spin - to.spin );

		solid.velocity = { velocity.x, velocity.y, velocity.z };
		solid.angular_velocity = { spin.x, spin.y, spin.z };
		solid.asleep = false;
		solid.sleep_time = 0.0f;
		world::cells_write ( in, move.one, in.types.rigid_body_3d, solid );

	}

	if ( world::cells_read ( in, move.one, in.types.rigid_body_2d, plain ) && plain.kind == lathe::BODY_DYNAMIC ) {

		stock::vector3 velocity = stock::rough ( crossing_velocity ( { plain.velocity.x, plain.velocity.y, 0.0 }, move.center, from, to ) );

		plain.velocity = { velocity.x, velocity.y };
		plain.angular_velocity += from.spin.z - to.spin.z;
		plain.asleep = false;
		plain.sleep_time = 0.0f;
		world::cells_write ( in, move.one, in.types.rigid_body_2d, plain );

	}

	if ( world::cells_read ( in, move.one, in.types.walker, walker ) ) {

		stock::vector3d velocity = crossing_velocity ( { walker.velocity.x, walker.velocity.y, walker.velocity.z }, placed.position, from, to );
		stock::vector3 ground = crossing_way ( { walker.ground.x, walker.ground.y, walker.ground.z }, from, to );

		turn = world::world_has ( in, move.one, in.types.position_2d ) ? stock::quaternion ( ) : crossing_upright ( turn );
		walker.velocity = { velocity.x, velocity.y, velocity.z };
		walker.ground = { ground.x, ground.y, ground.z };
		walker.stands_on = { };
		world::cells_write ( in, move.one, in.types.walker, walker );

	}

	if ( world::cells_read ( in, move.one, in.types.thrown, thrown ) ) {

		stock::vector3d velocity = crossing_velocity ( { thrown.velocity.x, thrown.velocity.y, thrown.velocity.z }, placed.position, from, to );
		stock::vector3 spin = crossing_way ( { thrown.spin.x, thrown.spin.y, thrown.spin.z }, from, to );

		thrown.velocity = { velocity.x, velocity.y, velocity.z };
		thrown.spin = { spin.x, spin.y, spin.z };
		thrown.sliding = false;
		thrown.resting = false;
		world::cells_write ( in, move.one, in.types.thrown, thrown );

	}

	crossing_legs ( in, move.one, from, to );
	enclosing_put ( in, move.one, to.one, crossing_point ( placed.position, from, to ), turn, placed.scale );

	const crossing_side& passed = to.one.valid ( ) && to.outer == from.one ? to : from;

	told.what = world::cells_entity ( move.one );
	told.enclosure = world::cells_entity ( passed.one );
	told.entered = &passed == &to;
	world::events_post ( in, in.types.enclosure_event, &told, sizeof ( told ) );

}

void play::crossing_legs ( world::world& in, world::entity one, const crossing_side& from, const crossing_side& to ) {

	const world::entity* below = nullptr;
	int32_t count = world::hierarchy_children ( in, one, below );
	animation::stride_state state;
	lathe::legs_3d kept;

	for ( int32_t i = 0; i < count; i++ )
		crossing_legs ( in, below [ i ], from, to );

	if ( !world::cells_read ( in, one, in.types.legs_3d, kept ) || !striding_state_read ( in, kept, state ) )
		return;

	for ( animation::stride_leg& leg : state.legs ) {

		leg.planted = crossing_point ( leg.planted, from, to );
		leg.from = crossing_point ( leg.from, from, to );
		leg.home = crossing_point ( leg.home, from, to );
		leg.up = crossing_way ( leg.up, from, to );

	}

	striding_state_write ( in, one, state );

}

stock::vector3d play::crossing_point ( stock::vector3d point, const crossing_side& from, const crossing_side& to ) {

	stock::vector3d made = from.one.valid ( ) ? stock::offset ( from.place, stock::rotate ( from.turn, stock::rough ( point ) ) ) : point;

	return to.one.valid ( ) ? stock::precise ( stock::rotate ( stock::conjugate ( to.turn ), stock::relative ( made, to.place ) ) ) : made;

}

stock::vector3d play::crossing_velocity ( stock::vector3d velocity, stock::vector3d at, const crossing_side& from, const crossing_side& to ) {

	stock::vector3 arm = stock::rotate ( from.turn, stock::rough ( at ) );
	stock::vector3 reach = from.one.valid ( ) ? stock::relative ( stock::offset ( from.place, arm ), to.place ) : stock::relative ( at, to.place );
	stock::vector3 carried = from.velocity + stock::cross ( from.spin, arm ) - to.velocity - stock::cross ( to.spin, reach );

	return stock::precise ( stock::rotate ( stock::conjugate ( to.turn ), stock::rotate ( from.turn, stock::rough ( velocity ) ) + carried ) );

}

stock::vector3 play::crossing_way ( stock::vector3 way, const crossing_side& from, const crossing_side& to ) {

	return stock::rotate ( stock::conjugate ( to.turn ), stock::rotate ( from.turn, way ) );

}

stock::quaternion play::crossing_upright ( stock::quaternion turn ) {

	stock::vector3 ahead = stock::rotate ( turn, { 0.0f, 0.0f, -1.0f } );

	return stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::atan2 ( -ahead.x, -ahead.z ) );

}