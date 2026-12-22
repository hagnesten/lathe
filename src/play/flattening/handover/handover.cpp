#include "play/flattening/handover/handover.h"
#include "play/flattening/flatten/flatten.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "world/queries/queries.h"
#include "world/links/transforms/transforms.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

void play::handover_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, HANDOVER_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( HANDOVER_SYSTEM );
	made.when = world::phase::TICK;
	made.run = handover_tick;
	made.module = -1;

	if ( types ) {

		const int32_t reads [ 8 ] = { types->tick, types->flatten_3d, types->collider_2d, types->scale, types->scale_2d, types->parent, types->children, types->outline_2d };
		const int32_t writes [ 8 ] = { types->handover_2d, types->position, types->rotation, types->position_2d, types->rotation_2d, types->rigid_body_2d, types->rigid_body_3d, types->collider_3d };

		for ( int32_t type : reads )
			if ( type >= 0 )
				made.reads.push ( type );

		for ( int32_t type : writes )
			if ( type >= 0 )
				made.writes.push ( type );

	}

	if ( world::schedule_find ( plan, BODIES_SYSTEM ) >= 0 )
		made.before.push ( stock::text ( BODIES_SYSTEM ) );

	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::handover_tick ( world::system_context& context ) {

	handover_all ( *context.in );

}

void play::handover_all ( world::world& in ) {

	if ( in.types.handover_2d < 0 )
		return;

	stock::list < world::entity > found;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.handover_2d, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			found.push ( chunk.ids [ r ] );

	if ( found.empty ( ) )
		return;

	stock::sort_stable ( found, [ ] ( world::entity a, world::entity b ) {

		return bodies_key ( a ) < bodies_key ( b );

	} );

	lathe::flatten_3d settings;
	bool viewed = flatten_read ( in, flatten_find ( in ), settings );
	flat_view view = silhouettes_view ( settings.turn );

	for ( world::entity one : found ) {

		lathe::handover_2d state;

		if ( !handover_read ( in, one, state ) )
			continue;

		if ( !state.free && state.leave != 0.0f )
			handover_leave ( in, one, state, viewed, view );
		else if ( state.free )
			handover_return ( in, one, state, viewed, view );
		else
			continue;

		handover_write ( in, one, state );

	}

}

bool play::handover_read ( const world::world& in, world::entity one, lathe::handover_2d& out ) {

	const uint8_t* cell = in.types.handover_2d >= 0 ? world::world_read ( in, one, in.types.handover_2d ) : nullptr;

	out = lathe::handover_2d ( );

	if ( !cell )
		return false;

	stock::bytes_copy ( &out, cell, TYPES_HANDOVER_2D_SIZE );

	return true;

}

void play::handover_write ( world::world& in, world::entity one, const lathe::handover_2d& from ) {

	uint8_t* cell = world::world_write ( in, one, in.types.handover_2d );

	if ( cell )
		stock::bytes_copy ( cell, &from, TYPES_HANDOVER_2D_SIZE );

}

bool play::handover_free ( const world::world& in, world::entity one ) {

	const uint8_t* cell = in.types.handover_2d >= 0 ? world::world_read ( in, one, in.types.handover_2d ) : nullptr;

	return cell && cell [ 9 ] != 0;

}

void play::handover_leave_out ( const world::world& in, stock::list < world::entity >& owners, bool flat ) {

	if ( in.types.handover_2d < 0 )
		return;

	int32_t kept = 0;

	for ( int32_t i = 0; i < owners.count ( ); i++ ) {

		bool held = world::world_has ( in, owners [ i ], in.types.handover_2d );
		bool free = held && handover_free ( in, owners [ i ] );

		if ( !held || free != flat )
			owners [ kept++ ] = owners [ i ];

	}

	owners.cut ( kept );

}

stock::vector3 play::handover_across ( stock::vector3 normal ) {

	stock::vector3 across = stock::cross ( { 0.0f, 1.0f, 0.0f }, normal );

	if ( !( stock::length_squared ( across ) > 0.0f ) )
		return { 1.0f, 0.0f, 0.0f };

	return stock::normalize ( across );

}

void play::handover_body ( const world::world& in, world::entity one, stock::vector3 velocity, stock::vector3 spin, lathe::rigid_body_3d& out ) {

	const uint8_t* cell = in.types.rigid_body_2d >= 0 ? world::world_read ( in, one, in.types.rigid_body_2d ) : nullptr;
	lathe::rigid_body_2d flat;

	if ( cell )
		stock::bytes_copy ( &flat, cell, sizeof ( flat ) );

	out = lathe::rigid_body_3d ( );
	out.kind = flat.kind;
	out.mass = flat.mass;
	out.linear_damping = flat.linear_damping;
	out.angular_damping = flat.angular_damping;
	out.gravity_scale = flat.gravity_scale;
	out.velocity = { velocity.x, velocity.y, velocity.z };
	out.angular_velocity = { spin.x, spin.y, spin.z };
	out.can_sleep = flat.can_sleep;
	out.lock_rotation = flat.lock_rotation;

}

void play::handover_solid ( const world::world& in, world::entity one, lathe::collider_3d& out ) {

	const uint8_t* cell = in.types.collider_2d >= 0 ? world::world_read ( in, one, in.types.collider_2d ) : nullptr;
	lathe::collider_2d flat;

	if ( cell )
		stock::bytes_copy ( &flat, cell, sizeof ( flat ) );

	out = lathe::collider_3d ( );
	out.shape = flat.shape == lathe::COLLIDER_2D_CIRCLE ? lathe::COLLIDER_SPHERE : flat.shape == lathe::COLLIDER_2D_CAPSULE ? lathe::COLLIDER_CAPSULE : lathe::COLLIDER_BOX;
	out.size = { flat.size.x, flat.size.y, flat.size.x };
	out.radius = flat.radius;
	out.height = flat.height;
	out.center = { flat.center.x, flat.center.y, 0.0f };

	physics::bounds box;

	if ( flat.shape == lathe::COLLIDER_2D_OUTLINE && bodies_extent ( in, one, { 1.0f, 1.0f, 1.0f }, true, box ) ) {

		out.size = { box.most.x - box.least.x, box.most.y - box.least.y, box.most.x - box.least.x };
		out.center = { ( box.least.x + box.most.x ) * 0.5f, ( box.least.y + box.most.y ) * 0.5f, 0.0f };

	}

	out.friction = flat.friction;
	out.bounce = flat.bounce;
	out.layer = flat.layer;
	out.sensor = flat.sensor;

}

void play::handover_leave ( world::world& in, world::entity one, lathe::handover_2d& state, bool viewed, const flat_view& view ) {

	bool flattened = viewed && flatten_lives_flat ( in, one );
	stock::vector3 normal = flattened ? view.toward : stock::vector3 { 0.0f, 0.0f, 1.0f };
	stock::vector3 across = flattened ? view.right : stock::vector3 { 1.0f, 0.0f, 0.0f };
	const stock::vector3 up = { 0.0f, 1.0f, 0.0f };
	world::placed_transform placed = world::transforms_world ( in, one );
	const uint8_t* cell = in.types.rigid_body_2d >= 0 ? world::world_read ( in, one, in.types.rigid_body_2d ) : nullptr;
	lathe::rigid_body_2d flat;

	if ( cell )
		stock::bytes_copy ( &flat, cell, sizeof ( flat ) );

	stock::quaternion held = placed.rotation.w < 0.0f ? stock::quaternion { -placed.rotation.x, -placed.rotation.y, -placed.rotation.z, -placed.rotation.w } : placed.rotation;
	float angle = flattened ? flatten_roll ( placed.rotation ) : 2.0f * stock::atan2 ( held.z, held.w );
	stock::vector3 velocity = across * flat.velocity.x + up * flat.velocity.y + normal * state.leave;
	lathe::rigid_body_3d body;
	lathe::collider_3d solid;
	bool shaped = in.types.collider_3d >= 0 && world::world_has ( in, one, in.types.collider_3d );
	stock::vector3d where = placed.position;
	stock::quaternion turn = placed.rotation;

	handover_body ( in, one, velocity, normal * flat.angular_velocity, body );

	if ( !shaped )
		handover_solid ( in, one, solid );

	if ( !flattened ) {

		where.z = 0.0;
		turn = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, angle );

		if ( in.types.position_2d >= 0 && world::world_has ( in, one, in.types.position_2d ) )
			world::world_remove ( in, one, in.types.position_2d );

		if ( in.types.rotation_2d >= 0 && world::world_has ( in, one, in.types.rotation_2d ) )
			world::world_remove ( in, one, in.types.rotation_2d );

	}

	flatten_place ( in, one, where, turn );

	uint8_t* written = world::world_has ( in, one, in.types.rigid_body_3d ) ? world::world_write ( in, one, in.types.rigid_body_3d ) : world::world_add ( in, one, in.types.rigid_body_3d );

	if ( written )
		stock::bytes_copy ( written, &body, sizeof ( body ) );

	if ( !shaped ) {

		written = world::world_add ( in, one, in.types.collider_3d );

		if ( written )
			stock::bytes_copy ( written, &solid, sizeof ( solid ) );

	}

	state.free = true;
	state.away = false;
	state.flattened = flattened;
	state.normal = { normal.x, normal.y, normal.z };
	state.depth = where.x * static_cast < double > ( normal.x ) + where.y * static_cast < double > ( normal.y ) + where.z * static_cast < double > ( normal.z );
	state.side = 0.0f;
	state.leave = 0.0f;

}

bool play::handover_return ( world::world& in, world::entity one, lathe::handover_2d& state, bool viewed, const flat_view& view ) {

	world::placed_transform placed = world::transforms_world ( in, one );
	stock::vector3 normal = { state.normal.x, state.normal.y, state.normal.z };
	double side = placed.position.x * static_cast < double > ( normal.x ) + placed.position.y * static_cast < double > ( normal.y ) + placed.position.z * static_cast < double > ( normal.z ) - state.depth;
	double reach = static_cast < double > ( stock::max ( state.reach, 0.0f ) );

	if ( stock::abs ( side ) > reach )
		state.away = true;

	bool crossed = state.side != 0.0f && ( state.side > 0.0f ) != ( side > 0.0 );
	bool back = state.back && state.away && ( stock::abs ( side ) <= reach || crossed );

	state.side = static_cast < float > ( side );

	if ( !back )
		return false;

	const uint8_t* cell = in.types.rigid_body_3d >= 0 ? world::world_read ( in, one, in.types.rigid_body_3d ) : nullptr;
	lathe::rigid_body_3d body;

	if ( cell )
		stock::bytes_copy ( &body, cell, sizeof ( body ) );

	const stock::vector3 up = { 0.0f, 1.0f, 0.0f };
	stock::vector3 across = handover_across ( normal );
	stock::vector3 velocity = { body.velocity.x, body.velocity.y, body.velocity.z };
	stock::vector3 spin = { body.angular_velocity.x, body.angular_velocity.y, body.angular_velocity.z };
	stock::vector3 lifted = stock::rotate ( placed.rotation, up );
	float angle = stock::atan2 ( -stock::dot ( lifted, across ), stock::dot ( lifted, up ) );
	stock::vector3d where = { placed.position.x - normal.x * side, placed.position.y - normal.y * side, placed.position.z - normal.z * side };
	stock::quaternion roll = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, angle );

	if ( state.flattened && viewed ) {

		flatten_place ( in, one, where, silhouettes_yaw ( view.turn ) * roll );

	} else {

		const double place [ 2 ] = { where.x, where.y };

		where.z = 0.0;
		flatten_place ( in, one, where, roll );

		uint8_t* spot = world::world_has ( in, one, in.types.position_2d ) ? world::world_write ( in, one, in.types.position_2d ) : world::world_add ( in, one, in.types.position_2d );

		if ( spot )
			stock::bytes_copy ( spot, place, 16 );

		spot = world::world_has ( in, one, in.types.rotation_2d ) ? world::world_write ( in, one, in.types.rotation_2d ) : world::world_add ( in, one, in.types.rotation_2d );

		if ( spot )
			stock::bytes_copy ( spot, &angle, 4 );

	}

	uint8_t* rigid = in.types.rigid_body_2d >= 0 && world::world_has ( in, one, in.types.rigid_body_2d ) ? world::world_write ( in, one, in.types.rigid_body_2d ) : nullptr;

	if ( rigid ) {

		const float flat [ 2 ] = { stock::dot ( velocity, across ), stock::dot ( velocity, up ) };
		float turning = stock::dot ( spin, normal );
		float rested = 0.0f;

		stock::bytes_copy ( rigid + 20, flat, 8 );
		stock::bytes_copy ( rigid + 28, &turning, 4 );
		stock::bytes_copy ( rigid + 32, &rested, 4 );
		rigid [ 37 ] = 0;

	}

	state.free = false;
	state.away = false;
	state.side = 0.0f;

	return true;

}

bool play::handover_plane ( const world::world& in, world::entity one, stock::vector3& normal, bool& spin ) {

	const uint8_t* cell = in.types.plane_3d >= 0 ? world::world_read ( in, one, in.types.plane_3d ) : nullptr;
	lathe::plane_3d plane;

	if ( !cell )
		return false;

	stock::bytes_copy ( &plane, cell, sizeof ( plane ) );

	stock::vector3 across = { plane.across.x, plane.across.y, plane.across.z };
	stock::vector3 up = { plane.up.x, plane.up.y, plane.up.z };
	stock::vector3 facing = stock::cross ( across, up );

	if ( !( stock::length_squared ( facing ) > 1.0e-12f ) )
		return false;

	normal = enclosing_way_back ( in, enclosing_of ( in, one ), stock::normalize ( facing ) );
	spin = plane.spin;

	return true;

}