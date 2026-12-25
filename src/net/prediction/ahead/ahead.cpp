#include "net/prediction/ahead/ahead.h"
#include "net/replication/lending/lending.h"
#include "net/replication/parentage/parentage.h"
#include "net/sessions/client_side/client_side.h"
#include "play/draping/draping.h"
#include "play/moving/moving.h"
#include "play/vehicles/vehicles.h"
#include "world/cells/cells.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"
#include "stock/memory/bytes/bytes.h"

bool net::ahead_covers ( const world::world& in, world::entity player, world::entity one, double slack ) {

	lathe::net_ahead rule;

	if ( player == one || !world::entities_alive ( in.entities, player ) || !world::cells_read ( in, one, in.types.net_ahead, rule ) || lending_slot ( in, one ) != LENDING_NOBODY )
		return false;

	stock::vector3 apart = stock::relative ( world::transforms_world ( in, one ).position, world::transforms_world ( in, player ).position );

	return stock::length ( apart ) <= rule.reach * slack;

}

bool net::ahead_spot_read ( const world::world& in, world::entity one, ahead_spot& out ) {

	lathe::position_2d flat;
	lathe::rotation_2d angle;

	if ( world::cells_read ( in, one, in.types.position, out.place ) ) {

		world::cells_read ( in, one, in.types.rotation, out.turn );

		return true;

	}

	if ( !world::cells_read ( in, one, in.types.position_2d, flat ) )
		return false;

	world::cells_read ( in, one, in.types.rotation_2d, angle );
	out.place = { flat.value.x, flat.value.y, 0.0 };
	out.turn = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, angle.angle );

	return true;

}

void net::ahead_spot_write ( world::world& in, world::entity one, const ahead_spot& from ) {

	if ( world::cells_write ( in, one, in.types.position, from.place ) ) {

		world::cells_write ( in, one, in.types.rotation, from.turn );

		return;

	}

	world::cells_write ( in, one, in.types.position_2d, lathe::position_2d { { from.place.x, from.place.y } } );
	world::cells_write ( in, one, in.types.rotation_2d, lathe::rotation_2d { 2.0f * stock::atan2 ( from.turn.z, from.turn.w ) } );

}

void net::ahead_tell ( world::world& in ) {

	stock::list < world::entity > all;

	if ( in.types.net_ahead < 0 )
		return;

	play::moving_gather ( in, in.types.net_ahead, all );

	for ( world::entity one : all )
		ahead_tell_one ( in, one );

}

void net::ahead_tell_one ( world::world& in, world::entity one ) {

	lathe::net_ahead told;
	lathe::walker walker;
	lathe::rigid_body_3d solid;
	lathe::rigid_body_2d flat;

	if ( !world::cells_read ( in, one, in.types.net_ahead, told ) )
		return;

	lathe::net_ahead before = told;

	if ( world::cells_read ( in, one, in.types.walker, walker ) ) {

		told.velocity = { static_cast < float > ( walker.velocity.x ), static_cast < float > ( walker.velocity.y ), static_cast < float > ( walker.velocity.z ) };

	} else if ( world::cells_read ( in, one, in.types.rigid_body_3d, solid ) ) {

		told.velocity = solid.velocity;
		told.angular_velocity = solid.angular_velocity;
		told.asleep = solid.asleep;

	} else if ( world::cells_read ( in, one, in.types.rigid_body_2d, flat ) ) {

		told.velocity = { flat.velocity.x, flat.velocity.y, 0.0f };
		told.angular_velocity = { 0.0f, 0.0f, flat.angular_velocity };
		told.asleep = flat.asleep;

	} else if ( world::world_has ( in, one, in.types.soft_body_3d ) ) {

		stock::list < uint8_t > shape;

		play::draping_lift ( in, one, shape );

		stock::vector3 speed = play::draping_speed ( shape );

		told.velocity = { speed.x, speed.y, speed.z };

	}

	if ( !stock::bytes_equal ( &told, &before, sizeof ( told ) ) )
		world::cells_write ( in, one, in.types.net_ahead, told );

}

void net::ahead_hear ( world::world& in, world::entity one ) {

	lathe::net_ahead told;
	lathe::walker walker;
	lathe::rigid_body_3d solid;
	lathe::rigid_body_2d flat;

	if ( !world::cells_read ( in, one, in.types.net_ahead, told ) )
		return;

	if ( world::cells_read ( in, one, in.types.walker, walker ) ) {

		walker.velocity = { told.velocity.x, told.velocity.y, told.velocity.z };
		world::cells_write ( in, one, in.types.walker, walker );

	} else if ( world::cells_read ( in, one, in.types.rigid_body_3d, solid ) ) {

		solid.velocity = told.velocity;
		solid.angular_velocity = told.angular_velocity;
		solid.sleep_time = told.asleep ? solid.sleep_time : 0.0f;
		solid.asleep = told.asleep;
		world::cells_write ( in, one, in.types.rigid_body_3d, solid );

	} else if ( world::cells_read ( in, one, in.types.rigid_body_2d, flat ) ) {

		flat.velocity = { told.velocity.x, told.velocity.y };
		flat.angular_velocity = told.angular_velocity.z;
		flat.sleep_time = told.asleep ? flat.sleep_time : 0.0f;
		flat.asleep = told.asleep;
		world::cells_write ( in, one, in.types.rigid_body_2d, flat );

	}

}

void net::ahead_drive_read ( const world::world& in, world::entity one, ahead_drive& out ) {

	stock::list < world::entity > found;

	out.on = world::cells_read ( in, one, in.types.vehicle, out.car );
	out.wheels.clear ( );

	if ( !out.on )
		return;

	play::vehicles_wheels ( in, one, found );

	for ( world::entity wheel : found ) {

		ahead_wheel& kept = out.wheels.emplace ( );

		kept.one = wheel;
		world::cells_read ( in, wheel, in.types.vehicle_wheel, kept.wheel );
		world::cells_read ( in, wheel, in.types.position, kept.place );
		world::cells_read ( in, wheel, in.types.rotation, kept.turn );

	}

}

void net::ahead_drive_write ( world::world& in, world::entity one, const ahead_drive& from ) {

	if ( !from.on )
		return;

	world::cells_write ( in, one, in.types.vehicle, from.car );

	for ( const ahead_wheel& kept : from.wheels ) {

		world::cells_write ( in, kept.one, in.types.vehicle_wheel, kept.wheel );
		world::cells_write ( in, kept.one, in.types.position, kept.place );
		world::cells_write ( in, kept.one, in.types.rotation, kept.turn );

	}

}

void net::ahead_shape_read ( const world::world& in, world::entity one, stock::list < uint8_t >& out ) {

	out.clear ( );

	if ( world::world_has ( in, one, in.types.soft_body_3d ) )
		play::draping_lift ( in, one, out );

}

void net::ahead_shape_write ( world::world& in, world::entity one, const stock::list < uint8_t >& from ) {

	lathe::net_ahead told;

	if ( from.empty ( ) || !world::cells_read ( in, one, in.types.net_ahead, told ) )
		return;

	stock::list < uint8_t > made = from;

	play::draping_hasten ( made, { told.velocity.x, told.velocity.y, told.velocity.z } );
	play::draping_lay ( in, made );

}

void net::ahead_motion_read ( const world::world& in, world::entity one, ahead_motion& out ) {

	out.walks = world::cells_read ( in, one, in.types.walker, out.walker );
	out.solid = world::cells_read ( in, one, in.types.rigid_body_3d, out.body );
	out.flat = world::cells_read ( in, one, in.types.rigid_body_2d, out.body_2d );
	ahead_drive_read ( in, one, out.drive );

}

void net::ahead_motion_write ( world::world& in, world::entity one, const ahead_motion& from ) {

	if ( from.walks )
		world::cells_write ( in, one, in.types.walker, from.walker );

	if ( from.solid )
		world::cells_write ( in, one, in.types.rigid_body_3d, from.body );

	if ( from.flat )
		world::cells_write ( in, one, in.types.rigid_body_2d, from.body_2d );

	ahead_drive_write ( in, one, from.drive );

}

int32_t net::ahead_find ( const ahead_group& of, uint32_t net ) {

	for ( int32_t i = 0; i < of.bodies.count ( ); i++ )
		if ( of.bodies [ i ].net == net )
			return i;

	return -1;

}

void net::ahead_choose ( client_side& of ) {

	const world::world& in = *of.in;

	for ( int32_t i = of.ahead.bodies.count ( ) - 1; i >= 0; i-- ) {

		ahead_body& one = of.ahead.bodies [ i ];
		const mirrored* known = mirror_find ( of.replicas, one.net, false );

		if ( !known || !( known->local == one.local ) || !world::entities_alive ( in.entities, one.local ) )
			of.ahead.bodies.remove ( i );
		else if ( !one.leaving && !ahead_covers ( in, of.owned, one.local, AHEAD_LEAVES ) )
			ahead_leave ( of, one );

	}

	for ( const mirrored& one : of.replicas.entities )
		if ( one.net != 0 && one.spawned && !one.ahead && one.owner != of.slot && world::entities_alive ( in.entities, one.local ) && ahead_covers ( in, of.owned, one.local, 1.0 ) )
			ahead_join ( of, one.net, one.local );

}

void net::ahead_join ( client_side& of, uint32_t net, world::entity one ) {

	int32_t at = ahead_find ( of.ahead, net );

	if ( at < 0 ) {

		at = of.ahead.bodies.count ( );
		of.ahead.bodies.emplace ( );

	}

	ahead_body& made = of.ahead.bodies [ at ];

	made.net = net;
	made.local = one;
	made.drawn = at == of.ahead.bodies.count ( ) - 1 && made.history.empty ( ) ? ahead_here ( of, made, true ) : made.drawn;
	made.leaving = false;
	made.crossing = true;
	made.history.clear ( );
	made.history.resize ( of.history.count ( ) );
	mirror_find ( of.replicas, net, false )->ahead = true;

}

void net::ahead_leave ( client_side& of, ahead_body& one ) {

	mirrored& known = *mirror_find ( of.replicas, one.net, false );
	const published_state* newest = mirror_newest ( known );

	one.leaving = true;
	one.crossing = true;
	known.ahead = false;

	if ( newest ) {

		state_write ( *of.in, of.replicas.catalog, one.local, newest->state, of.replicas.ids );
		ahead_hear ( *of.in, one.local );
		known.applied = newest->snapshot;

	}

}

const net::entity_state* net::ahead_truth ( const client_side& of, uint32_t net ) {

	const int32_t* row = of.replicas.told_all ? of.replicas.by_net.find ( net ) : nullptr;
	const published_state* newest = row ? mirror_newest ( of.replicas.entities [ *row ] ) : nullptr;
	const entity_state* truth = newest ? &newest->state : nullptr;

	for ( const decoded& one : of.replicas.scratch )
		if ( one.net == net )
			truth = &one.state;

	return truth && parentage_known ( *of.in, truth->link, of.replicas.ids ) ? truth : nullptr;

}

bool net::ahead_right ( const client_side& of, int64_t tick ) {

	for ( const ahead_body& one : of.ahead.bodies ) {

		const ahead_state* kept = one.leaving ? nullptr : &one.history [ static_cast < int32_t > ( tick % one.history.count ( ) ) ];
		const entity_state* truth = kept ? ahead_truth ( of, one.net ) : nullptr;

		if ( kept && ( kept->tick != tick || ( truth && !state_close ( of.replicas.catalog, kept->state, *truth, of.settings.close ) ) ) )
			return false;

	}

	return true;

}

net::ahead_spot net::ahead_here ( const client_side& of, const ahead_body& one, bool late ) {

	ahead_spot made;
	pose_sample seen;

	ahead_spot_read ( *of.in, one.local, made );

	if ( !late || !interpolator_sample ( of.poses, one.net, of.view_time, seen ) )
		return made;

	if ( seen.has_place )
		made.place = { seen.place [ 0 ], seen.place [ 1 ], seen.place [ 2 ] };

	if ( seen.has_turn )
		made.turn = { seen.turn [ 0 ], seen.turn [ 1 ], seen.turn [ 2 ], seen.turn [ 3 ] };

	return made;

}

net::ahead_spot net::ahead_shifted ( const ahead_spot& from, const ahead_body& by, double left ) {

	float part = static_cast < float > ( left );

	return { stock::offset ( from.place, by.moved * part ), stock::normalize ( stock::nlerp ( stock::quaternion ( ), by.turned, part ) * from.turn ) };

}

void net::ahead_look ( client_side& of ) {

	for ( ahead_body& one : of.ahead.bodies )
		one.drawn = ahead_shifted ( ahead_here ( of, one, one.leaving ), one, 1.0 );

}

void net::ahead_put ( client_side& of, int64_t tick ) {

	for ( ahead_body& one : of.ahead.bodies ) {

		if ( one.leaving )
			continue;

		ahead_state& kept = one.history [ static_cast < int32_t > ( tick % one.history.count ( ) ) ];
		const entity_state* truth = ahead_truth ( of, one.net );

		if ( kept.tick != tick ) {

			ahead_drive_read ( *of.in, one.local, kept.drive );
			ahead_shape_read ( *of.in, one.local, kept.shape );

		}

		if ( truth )
			kept.state = *truth;
		else if ( kept.tick != tick )
			state_read ( *of.in, of.replicas.catalog, one.local, of.replicas.ids, kept.state );

		kept.tick = tick;

	}

	ahead_write ( of, tick );

}

void net::ahead_write ( client_side& of, int64_t tick ) {

	stock::list < const ahead_body* > held;

	for ( const ahead_body& one : of.ahead.bodies )
		if ( !one.leaving && one.history [ static_cast < int32_t > ( tick % one.history.count ( ) ) ].tick == tick && world::entities_alive ( of.in->entities, one.local ) )
			held.push ( &one );

	for ( const ahead_body* one : held )
		parentage_loosen ( *of.in, one->local, one->history [ static_cast < int32_t > ( tick % one->history.count ( ) ) ].state.link, of.replicas.ids );

	for ( const ahead_body* one : held ) {

		const ahead_state& kept = one->history [ static_cast < int32_t > ( tick % one->history.count ( ) ) ];

		ahead_drive_write ( *of.in, one->local, kept.drive );
		state_write ( *of.in, of.replicas.catalog, one->local, kept.state, of.replicas.ids );
		ahead_hear ( *of.in, one->local );
		ahead_shape_write ( *of.in, one->local, kept.shape );

	}

}

void net::ahead_keep ( client_side& of, int64_t tick ) {

	for ( ahead_body& one : of.ahead.bodies ) {

		if ( one.leaving || !world::entities_alive ( of.in->entities, one.local ) )
			continue;

		ahead_state& kept = one.history [ static_cast < int32_t > ( tick % one.history.count ( ) ) ];

		kept.tick = tick;
		ahead_tell_one ( *of.in, one.local );
		state_read ( *of.in, of.replicas.catalog, one.local, of.replicas.ids, kept.state );
		ahead_drive_read ( *of.in, one.local, kept.drive );
		ahead_shape_read ( *of.in, one.local, kept.shape );

	}

}

void net::ahead_finish ( client_side& of ) {

	for ( ahead_body& one : of.ahead.bodies ) {

		if ( !world::entities_alive ( of.in->entities, one.local ) )
			continue;

		ahead_spot now = ahead_here ( of, one, one.leaving );

		one.moved = stock::relative ( one.drawn.place, now.place );
		one.turned = stock::normalize ( one.drawn.turn * stock::conjugate ( now.turn ) );

		float apart = stock::length ( one.moved );

		if ( one.crossing || apart <= of.settings.snap )
			continue;

		lathe::net_ahead told;

		world::cells_read ( *of.in, one.local, of.in->types.net_ahead, told );
		one.crossing = apart <= of.settings.snap + stock::length ( stock::vector3 { told.velocity.x, told.velocity.y, told.velocity.z } ) * static_cast < float > ( static_cast < double > ( of.tick - of.snapshot_tick ) * of.step );

		if ( one.crossing )
			continue;

		one.moved = stock::vector3 ( );
		one.turned = stock::quaternion ( );

	}

}

double net::ahead_left ( const client_side& of, const ahead_body& one, double ticks ) {

	double settle = one.crossing ? stock::max ( of.settings.settle, AHEAD_HANDOVER ) : of.settings.settle;

	return settle > 0.0 ? stock::exp2 ( -ticks * client_side_interval ( of ) / settle ) : 0.0;

}

void net::ahead_settle ( client_side& of ) {

	for ( int32_t i = of.ahead.bodies.count ( ) - 1; i >= 0; i-- ) {

		ahead_body& one = of.ahead.bodies [ i ];

		float left = static_cast < float > ( ahead_left ( of, one, 1.0 ) );

		one.moved = one.moved * left;
		one.turned = stock::nlerp ( stock::quaternion ( ), one.turned, left );

		if ( stock::length ( one.moved ) >= AHEAD_SETTLED || stock::abs ( one.turned.w ) <= AHEAD_TURNED )
			continue;

		one.crossing = false;

		if ( one.leaving )
			of.ahead.bodies.remove ( i );

	}

}

void net::ahead_draw ( client_side& of, double part ) {

	world::world& in = *of.in;

	of.ahead.saved.clear ( );

	for ( const ahead_body& one : of.ahead.bodies ) {

		ahead_saved kept;

		if ( !world::entities_alive ( in.entities, one.local ) || !ahead_spot_read ( in, one.local, kept.spot ) )
			continue;

		kept.one = one.local;
		world::cells_read ( in, one.local, in.types.rotation_2d, kept.angle );
		of.ahead.saved.push ( kept );
		ahead_spot_write ( in, one.local, ahead_shifted ( kept.spot, one, ahead_left ( of, one, part ) ) );

	}

}

void net::ahead_draw_end ( client_side& of ) {

	for ( const ahead_saved& kept : of.ahead.saved ) {

		ahead_spot_write ( *of.in, kept.one, kept.spot );
		world::cells_write ( *of.in, kept.one, of.in->types.rotation_2d, kept.angle );

	}

	of.ahead.saved.clear ( );

}