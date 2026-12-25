#include "play/moving/moving.h"
#include "play/sharing/sharing.h"
#include "play/bodies/bodies.h"
#include "play/crossing/crossing.h"
#include "play/enclosing/enclosing.h"
#include "play/zoning/zoning.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/resources/resources.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void play::moving_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, MOVING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( MOVING_SYSTEM );
	made.when = world::phase::TICK;
	made.run = moving_tick;
	made.module = -1;
	made.after.push ( stock::text ( CROSSING_SYSTEM ) );
	made.before.push ( stock::text ( BODIES_SYSTEM ) );

	if ( types ) {

		const int32_t reads [ 3 ] = { types->physics_state, types->force_zone_3d, types->force_zone_2d };
		const int32_t writes [ 9 ] = { types->position, types->position_2d, types->rotation, types->rigid_body_3d, types->rigid_body_2d, types->walker, types->walker_event, types->thrown, types->thrown_event };

		sharing_reads ( *types, made.reads );

		for ( int32_t type : reads )
			if ( type >= 0 )
				made.reads.push ( type );

		for ( int32_t type : writes )
			if ( type >= 0 )
				made.writes.push ( type );

	}

	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::moving_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	const uint8_t* ticked = world::resource_read ( in, in.types.tick );
	double step = BODIES_STEP;
	stock::list < world::entity > movers;

	if ( ticked )
		stock::bytes_copy ( &step, ticked, 8 );

	if ( !( step > 0.0 ) )
		return;

	moving_gather ( in, in.types.walker, movers );

	for ( world::entity one : movers )
		moving_walk ( in, one, step );

	moving_gather ( in, in.types.thrown, movers );

	for ( world::entity one : movers )
		moving_fly ( in, one, step );

}

void play::moving_gather ( const world::world& in, int32_t type, stock::list < world::entity >& out ) {

	out.clear ( );

	for ( const world::table& rows : in.tables ) {

		if ( rows.rows == 0 || world::table_column_of ( rows, type ) == TABLE_NO_COLUMN || world::world_rests ( in, rows ) )
			continue;

		for ( int32_t c = 0; c < rows.chunks.count ( ); c++ )
			for ( int32_t r = 0; r < rows.chunks [ c ].rows; r++ )
				out.push ( world::table_entities ( rows, c ) [ r ] );

	}

	stock::sort_stable ( out, [ ] ( world::entity a, world::entity b ) {

		return bodies_key ( a ) < bodies_key ( b );

	} );

}

void play::moving_walk ( world::world& in, world::entity one, double step ) {

	lathe::walker who;
	world::entity within = enclosing_of ( in, one );
	moving_place at = moving_read ( in, one );
	physics::walk_settings how;
	physics::walk_state state;
	physics::walk_order orders [ LATHE_WALKER_ORDERS ];
	stock::list < physics::walk_event > events;
	stock::list < physics::walk_water > waters;
	stock::list < physics::walk_ladder > ladders;

	stock::bytes_copy ( &who, world::world_read ( in, one, in.types.walker ), sizeof ( who ) );

	stock::vector3 carry = enclosing_way_back ( in, within, { who.carry.x, who.carry.y, who.carry.z } );
	float carried = who.carried;

	who.carry = { };
	who.carried = 0.0f;

	if ( who.placed ) {

		who.placed = false;
		who.velocity = { };
		who.in_air = 0.0;
		who.stands_on = { };
		who.jump = false;
		who.order_count = 0;
		world::cells_write ( in, one, in.types.walker, who );

		return;

	}

	int32_t count = static_cast < int32_t > ( stock::min ( who.order_count, static_cast < uint32_t > ( LATHE_WALKER_ORDERS ) ) );

	auto wish_of = [ & ] ( lathe::vector3 wish ) {

		stock::vector3 turned = enclosing_way_back ( in, within, { wish.x, wish.y, wish.z } );

		return stock::vector3d { static_cast < double > ( turned.x ), static_cast < double > ( turned.y ), at.flat ? 0.0 : static_cast < double > ( turned.z ) };

	};

	if ( count == 0 )
		orders [ count++ ] = { 0.0, wish_of ( who.wish ), who.jump, who.crouch, who.drop };
	else
		for ( int32_t i = 0; i < count; i++ )
			orders [ i ] = { static_cast < double > ( who.orders [ i ].at ) * step, wish_of ( who.orders [ i ].wish ), ( who.orders [ i ].keys & lathe::WALKER_JUMP ) != 0, ( who.orders [ i ].keys & lathe::WALKER_CROUCH ) != 0, ( who.orders [ i ].keys & lathe::WALKER_DROP ) != 0 };

	world::entity stands_on;

	stock::bytes_copy ( &stands_on, &who.stands_on, 8 );
	state.place = at.position;
	state.velocity = { who.velocity.x, who.velocity.y, who.velocity.z };
	state.ground = { who.ground.x, who.ground.y, who.ground.z };
	state.in_air = who.in_air;
	state.jump_asked = who.jump_asked;
	state.stands_on = stands_on.valid ( ) ? bodies_key ( stands_on ) : 0;
	state.stands_at = { who.stands_at.x, who.stands_at.y, who.stands_at.z };
	state.grounded = who.grounded;
	state.crouched = who.crouched;
	state.jumped = who.jumped;
	state.swimming = who.swimming;
	state.climbing = who.climbing;
	moving_settings ( who, how );
	how.carry = stock::vector3d { static_cast < double > ( carry.x ), 0.0, at.flat ? 0.0 : static_cast < double > ( carry.z ) } * ( 1.0 / step );
	how.carried = static_cast < double > ( stock::min ( carried, 1.0f ) );

	{

		shared_reading shared ( in, at.flat );

		how.gravity = stock::max ( -enclosing_pull ( in, shared.of, within, at.position ).y, 0.0 ) * static_cast < double > ( who.gravity_scale );
		how.filter.frame = enclosing_find ( shared.of, within );
		moving_waters ( in, shared.of, how.filter.frame, waters, ladders );
		how.waters = waters.data ( );
		how.water_count = waters.count ( );
		how.ladders = ladders.data ( );
		how.ladder_count = ladders.count ( );
		how.filter.skip = sharing_find ( shared.of, one );
		physics::walking_step ( shared.of.space, how, orders, count, step, state, events );

	}

	for ( const physics::walk_event& met : events ) {

		lathe::walker_event told;
		world::entity other = moving_entity ( met.key );
		stock::vector3 point = stock::rough ( enclosing_point ( in, within, physics::frames_whole ( met.point, met.block ) ) );
		stock::vector3 normal = enclosing_way ( in, within, met.normal );

		stock::bytes_copy ( &told.walker, &one, 8 );
		stock::bytes_copy ( &told.other, &other, 8 );
		told.point = { point.x, point.y, point.z };
		told.normal = { normal.x, normal.y, normal.z };
		told.speed = static_cast < float > ( met.speed );
		told.fraction = static_cast < float > ( met.time / step );
		told.kind = static_cast < uint32_t > ( met.kind );
		world::events_post ( in, in.types.walker_event, &told, sizeof ( told ) );

		if ( met.kind == physics::walk_happening::BUMPED )
			moving_push ( in, met, who.mass, at.flat );

	}

	stands_on = moving_entity ( state.grounded ? state.stands_on : 0 );
	at.position = state.place;
	moving_write ( in, one, at );
	who.velocity = { state.velocity.x, state.velocity.y, state.velocity.z };
	who.ground = { state.ground.x, state.ground.y, state.ground.z };
	who.in_air = state.in_air;
	who.jump_asked = state.jump_asked;
	stock::bytes_copy ( &who.stands_on, &stands_on, 8 );
	who.stands_at = { state.stands_at.x, state.stands_at.y, state.stands_at.z };
	who.grounded = state.grounded;
	who.crouched = state.crouched;
	who.jumped = state.jumped;
	who.swimming = state.swimming;
	who.climbing = state.climbing;
	who.jump = false;
	who.order_count = 0;
	stock::bytes_copy ( world::world_write ( in, one, in.types.walker ), &who, sizeof ( who ) );

}

void play::moving_waters ( const world::world& in, const shared_space& of, int32_t frame, stock::list < physics::walk_water >& out, stock::list < physics::walk_ladder >& ladders ) {

	stock::list < world::entity > found;

	moving_gather ( in, of.flat ? in.types.force_zone_2d : in.types.force_zone_3d, found );

	for ( world::entity one : found ) {

		physics::zone made;

		if ( !zoning_read ( in, of, one, made ) || made.frame != frame )
			continue;

		if ( made.kind == physics::zone_kind::CLIMB && made.body != SPACE_NONE )
			ladders.push ( moving_ladder ( made, of.flat ) );

		if ( made.kind != physics::zone_kind::WATER )
			continue;

		physics::water_line line = physics::zones_surface ( of.space, made );

		if ( line.up.y > MOVING_LEVEL )
			out.push ( { made.body, static_cast < double > ( line.height ) + static_cast < double > ( stock::dot ( line.up, made.block ) ), stock::precise ( physics::pose_vector ( made.place, made.flow ) ) } );

	}

}

physics::walk_ladder play::moving_ladder ( const physics::zone& from, bool flat ) {

	physics::walk_ladder made;
	stock::vector3d up = stock::precise ( physics::pose_vector ( from.place, { 0.0f, 1.0f, 0.0f } ) );
	stock::vector3d out = stock::precise ( physics::pose_vector ( from.place, from.push ) );

	made.body = from.body;
	made.flow = stock::precise ( physics::pose_vector ( from.place, from.flow ) );
	made.up = up.y > static_cast < double > ( MOVING_LEANING ) ? stock::normalize ( up ) : stock::vector3d { 0.0, 1.0, 0.0 };
	out = out - made.up * stock::dot ( out, made.up );

	if ( flat || stock::length ( out ) < static_cast < double > ( MOVING_FACING ) )
		return made;

	made.out = stock::normalize ( out );
	made.side = stock::cross ( made.up, made.out );

	return made;

}

void play::moving_fly ( world::world& in, world::entity one, double step ) {

	lathe::thrown what;
	world::entity within = enclosing_of ( in, one );
	moving_place at = moving_read ( in, one );
	physics::fly_settings how;
	physics::fly_state state;
	stock::list < physics::fly_event > events;

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.thrown ), sizeof ( what ) );

	if ( what.resting )
		return;

	double from = static_cast < double > ( stock::clamp ( what.moment, 0.0f, 1.0f ) ) * step;

	{

		shared_reading shared ( in, at.flat );

		moving_flight ( in, shared.of, one, what, at, how, state );
		physics::flying_step ( shared.of.space, how, from, step, state, events );

	}

	for ( const physics::fly_event& met : events ) {

		lathe::thrown_event told;
		world::entity other = moving_entity ( met.key );
		stock::vector3 point = stock::rough ( enclosing_point ( in, within, physics::frames_whole ( met.point, met.block ) ) );
		stock::vector3 normal = enclosing_way ( in, within, met.normal );

		stock::bytes_copy ( &told.thrown, &one, 8 );
		stock::bytes_copy ( &told.other, &other, 8 );
		told.point = { point.x, point.y, point.z };
		told.normal = { normal.x, normal.y, normal.z };
		told.speed = static_cast < float > ( met.speed );
		told.fraction = static_cast < float > ( met.time / step );
		told.rested = met.rested;
		world::events_post ( in, in.types.thrown_event, &told, sizeof ( told ) );

	}

	if ( !events.empty ( ) || state.sliding ) {

		stock::vector3 rolled = events.empty ( ) ? state.ground : events [ events.count ( ) - 1 ].normal;
		stock::vector3 turned = stock::cross ( rolled, stock::rough ( state.velocity ) ) * ( 1.0f / stock::max ( what.radius, BODIES_SMALLEST ) );

		what.spin = { turned.x, turned.y, turned.z };

	}

	stock::vector3 spin = { at.flat ? 0.0f : what.spin.x, at.flat ? 0.0f : what.spin.y, what.spin.z };
	float rate = stock::length ( spin );

	at.position = state.place;

	if ( rate > 0.0f )
		at.rotation = stock::normalize ( stock::axis_angle ( spin / rate, rate * static_cast < float > ( step - from ) ) * at.rotation );

	moving_write ( in, one, at );
	what.velocity = { state.velocity.x, state.velocity.y, state.velocity.z };
	what.ground = { state.ground.x, state.ground.y, state.ground.z };
	what.sliding = state.sliding;
	what.resting = state.resting;
	what.moment = 0.0f;
	stock::bytes_copy ( world::world_write ( in, one, in.types.thrown ), &what, sizeof ( what ) );

}

void play::moving_flight ( const world::world& in, const shared_space& of, world::entity one, const lathe::thrown& what, const moving_place& at, physics::fly_settings& how, physics::fly_state& state ) {

	world::entity thrower;
	world::entity within = enclosing_of ( in, one );

	stock::bytes_copy ( &thrower, &what.thrower, 8 );
	state.place = at.position;
	state.velocity = { what.velocity.x, what.velocity.y, at.flat ? 0.0 : what.velocity.z };
	state.ground = { what.ground.x, what.ground.y, what.ground.z };
	state.sliding = what.sliding;
	state.resting = what.resting;
	how.radius = static_cast < double > ( what.radius );
	how.gravity = enclosing_pull ( in, of, within, at.position ) * static_cast < double > ( what.gravity_scale );
	how.filter.frame = enclosing_find ( of, within );
	how.bounce = static_cast < double > ( what.bounce );
	how.friction = static_cast < double > ( what.friction );
	how.rest_speed = static_cast < double > ( what.rest_speed );
	how.filter.layers = what.layers;
	how.filter.one_way = physics::one_way_rule::OBEY;
	how.filter.skip = sharing_find ( of, one );
	how.filter.skip_too = sharing_find ( of, thrower );

}

play::moving_place play::moving_read ( const world::world& in, world::entity one ) {

	moving_place made;
	world::placed_transform placed = enclosing_place ( in, one );

	made.flat = world::world_has ( in, one, in.types.position_2d );
	made.position = placed.position;
	made.rotation = placed.rotation;

	if ( made.flat )
		made.position.z = 0.0;

	return made;

}

void play::moving_write ( world::world& in, world::entity one, const moving_place& at ) {

	world::entity above = world::hierarchy_parent ( in, one );
	stock::vector3d position = at.position;
	stock::quaternion rotation = at.rotation;
	int32_t place_type = at.flat ? in.types.position_2d : in.types.position;

	if ( above.valid ( ) )
		bodies_into_parent ( in, above, position, rotation );

	uint8_t* place = world::world_has ( in, one, place_type ) ? world::world_write ( in, one, place_type ) : world::world_add ( in, one, place_type );

	stock::bytes_copy ( place, &position, at.flat ? 16 : 24 );

	if ( at.flat && world::world_has ( in, one, in.types.rotation_2d ) ) {

		float angle = 2.0f * stock::atan2 ( rotation.z, rotation.w );

		stock::bytes_copy ( world::world_write ( in, one, in.types.rotation_2d ), &angle, 4 );

	}

	if ( !at.flat && world::world_has ( in, one, in.types.rotation ) )
		stock::bytes_copy ( world::world_write ( in, one, in.types.rotation ), &rotation, 16 );

}

world::entity play::moving_entity ( uint64_t key ) {

	return key == 0 || ( key & BODIES_TILE_KEY ) != 0 ? world::entity ( ) : world::entity { static_cast < uint32_t > ( key >> 32 ), static_cast < uint32_t > ( key ) };

}

void play::moving_settings ( const lathe::walker& from, physics::walk_settings& out ) {

	out.radius = static_cast < double > ( from.radius );
	out.height = static_cast < double > ( from.height );
	out.crouch_height = static_cast < double > ( from.crouch_height );
	out.step = static_cast < double > ( from.step );
	out.slope = static_cast < double > ( stock::cos ( stock::radians ( from.slope ) ) );
	out.speed = static_cast < double > ( from.speed );
	out.crouch_speed = static_cast < double > ( from.crouch_speed );
	out.quicken = static_cast < double > ( from.acceleration );
	out.slow = static_cast < double > ( from.braking );
	out.air_quicken = static_cast < double > ( from.air_acceleration );
	out.jump_height = static_cast < double > ( from.jump_height );
	out.late_jump = static_cast < double > ( from.late_jump );
	out.early_jump = static_cast < double > ( from.early_jump );
	out.swim_speed = static_cast < double > ( from.swim_speed );
	out.swim_quicken = static_cast < double > ( from.swim_acceleration );
	out.swim_slow = static_cast < double > ( from.swim_braking );
	out.swim_rise = static_cast < double > ( from.swim_rise );
	out.swim_depth = static_cast < double > ( from.swim_depth );
	out.swim_jump_height = static_cast < double > ( from.swim_jump_height );
	out.climb_speed = static_cast < double > ( from.climb_speed );
	out.climb_quicken = static_cast < double > ( from.climb_acceleration );
	out.climb_jump_speed = static_cast < double > ( from.climb_jump_speed );
	out.filter.layers = from.layers;
	out.filter.one_way = physics::one_way_rule::OBEY;

}

void play::moving_push ( world::world& in, const physics::walk_event& met, float mass, bool flat ) {

	world::entity other = moving_entity ( met.key );
	int32_t type = flat ? in.types.rigid_body_2d : in.types.rigid_body_3d;

	if ( !other.valid ( ) || !world::world_has ( in, other, type ) )
		return;

	auto push = [ & ] ( auto body ) {

		stock::bytes_copy ( &body, world::world_read ( in, other, type ), sizeof ( body ) );

		if ( body.kind != lathe::BODY_DYNAMIC )
			return;

		float gained = static_cast < float > ( met.speed ) * mass / ( mass + body.mass );

		body.velocity.x -= met.normal.x * gained;
		body.velocity.y -= met.normal.y * gained;

		if constexpr ( sizeof ( body.velocity ) == 12 )
			body.velocity.z -= met.normal.z * gained;

		body.asleep = false;
		body.sleep_time = 0.0f;
		stock::bytes_copy ( world::world_write ( in, other, type ), &body, sizeof ( body ) );

	};

	if ( flat )
		push ( lathe::rigid_body_2d ( ) );
	else
		push ( lathe::rigid_body_3d ( ) );

}