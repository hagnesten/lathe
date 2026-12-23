#include "play/following/following.h"
#include "play/bodies/bodies.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/positions/positions.h"
#include "stock/math/scalar/scalar.h"

void play::following_add ( world::schedule& plan ) {

	if ( world::schedule_find ( plan, FOLLOWING_SYSTEM ) >= 0 )
		return;

	world::system_record made;

	made.name = stock::text ( FOLLOWING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = following_tick;
	made.module = -1;
	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::following_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < world::entity > followers;
	stock::list < uint8_t > waiting;

	if ( in.types.follow < 0 )
		return;

	world::query_add ( all, in.types.follow, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			followers.push ( chunk.ids [ r ] );

	if ( followers.empty ( ) )
		return;

	stock::sort_stable ( followers, [ ] ( world::entity a, world::entity b ) {

		return bodies_key ( a ) < bodies_key ( b );

	} );

	waiting.resize ( in.entities.slots.count ( ) );

	for ( uint8_t& mark : waiting )
		mark = 0;

	for ( world::entity one : followers )
		waiting [ static_cast < int32_t > ( one.index ) ] = 1;

	for ( world::entity one : followers )
		following_settle ( in, one, waiting, 0 );

}

void play::following_settle ( world::world& in, world::entity one, stock::list < uint8_t >& waiting, int32_t depth ) {

	lathe::follow how;
	world::placed_transform goal;

	if ( waiting [ static_cast < int32_t > ( one.index ) ] == 0 || !world::cells_read ( in, one, in.types.follow, how ) )
		return;

	waiting [ static_cast < int32_t > ( one.index ) ] = 0;

	if ( depth < FOLLOWING_DEPTH ) {

		for ( const lathe::entity& target : how.targets )
			for ( world::entity above = world::cells_link ( in, target ); above.valid ( ); above = world::hierarchy_parent ( in, above ) )
				following_settle ( in, above, waiting, depth + 1 );

		for ( world::entity above = world::hierarchy_parent ( in, one ); above.valid ( ); above = world::hierarchy_parent ( in, above ) )
			following_settle ( in, above, waiting, depth + 1 );

	}

	if ( following_goal ( in, one, how, goal ) )
		following_put ( in, one, how, goal );

}

bool play::following_goal ( const world::world& in, world::entity one, const lathe::follow& how, world::placed_transform& out ) {

	if ( !world::transforms_placed ( in, one ) )
		return false;

	bool flat = world::world_has ( in, one, in.types.position_2d );
	world::placed_transform now = world::transforms_world ( in, one );
	world::placed_transform rest = now;
	stock::vector3d origin;
	stock::vector3d place;
	stock::vector3d seen;
	stock::quaternion first;
	stock::quaternion turned = { 0.0f, 0.0f, 0.0f, 0.0f };
	stock::vector3 size;
	float total = 0.0f;

	for ( int32_t i = 0; i < LATHE_FOLLOW_TARGETS; i++ ) {

		world::entity target = world::cells_link ( in, how.targets [ i ] );
		float share = how.weights [ i ];

		if ( !target.valid ( ) || !( share > 0.0f ) || !world::transforms_placed ( in, target ) || world::world_has ( in, target, in.types.resting ) )
			continue;

		world::placed_transform led = world::transforms_world ( in, target );
		stock::vector3 by = { how.offsets [ i ].x, how.offsets [ i ].y, how.offsets [ i ].z };
		stock::quaternion twist = { how.twists [ i ].x, how.twists [ i ].y, how.twists [ i ].z, how.twists [ i ].w };
		stock::quaternion facing = stock::normalize ( led.rotation * twist );

		if ( total == 0.0f ) {

			origin = led.position;
			first = facing;

		}

		float side = stock::dot ( facing, first ) < 0.0f ? -share : share;

		place = place + ( stock::offset ( led.position, how.carried ? stock::rotate ( led.rotation, by ) : by ) - origin ) * static_cast < double > ( share );
		seen = seen + ( led.position - origin ) * static_cast < double > ( share );
		turned = { turned.x + facing.x * side, turned.y + facing.y * side, turned.z + facing.z * side, turned.w + facing.w * side };
		size = size + led.scale * share;
		total += share;

	}

	if ( total == 0.0f )
		return false;

	float amount = stock::max ( 0.0f, stock::min ( how.amount, 1.0f ) );
	double part = 1.0 / static_cast < double > ( total );
	world::entity parent = world::hierarchy_parent ( in, one );

	if ( amount < 1.0f ) {

		rest.position = stock::precise ( stock::vector3 { how.rest_place.x, how.rest_place.y, how.rest_place.z } );
		rest.rotation = stock::normalize ( stock::quaternion { how.rest_turn.x, how.rest_turn.y, how.rest_turn.z, how.rest_turn.w } );
		rest.scale = { how.rest_size.x, how.rest_size.y, how.rest_size.z };

		if ( parent.valid ( ) )
			rest = world::transforms_combine ( world::transforms_world ( in, parent ), rest );

	}

	out = now;

	if ( how.place ) {

		stock::vector3d wanted = origin + place * part;
		stock::vector3d blended = amount < 1.0f ? stock::lerp ( rest.position, wanted, static_cast < double > ( amount ) ) : wanted;

		out.position = { how.along_x ? blended.x : now.position.x, how.along_y ? blended.y : now.position.y, how.along_z && !flat ? blended.z : now.position.z };

	}

	if ( how.turn == lathe::FOLLOW_COPY ) {

		out.rotation = stock::slerp ( rest.rotation, stock::normalize ( turned ), amount );

	} else if ( how.turn == lathe::FOLLOW_FACE ) {

		stock::vector3 toward = stock::relative ( origin + seen * part, out.position );

		if ( flat )
			toward.z = 0.0f;

		if ( stock::dot ( toward, toward ) > FOLLOWING_CLOSE * FOLLOWING_CLOSE )
			out.rotation = stock::slerp ( rest.rotation, following_facing ( how, toward, flat ), amount );

	}

	if ( how.size ) {

		stock::vector3 wanted = size * static_cast < float > ( part ) * stock::vector3 { how.sizing.x, how.sizing.y, how.sizing.z };

		out.scale = rest.scale + ( wanted - rest.scale ) * amount;

	}

	return true;

}

stock::quaternion play::following_facing ( const lathe::follow& how, stock::vector3 toward, bool flat ) {

	stock::vector3 front = { how.front.x, how.front.y, how.front.z };
	stock::vector3 up = { how.up.x, how.up.y, how.up.z };
	stock::quaternion twist = { how.twists [ 0 ].x, how.twists [ 0 ].y, how.twists [ 0 ].z, how.twists [ 0 ].w };

	if ( flat ) {

		float from = front.x * front.x + front.y * front.y > FOLLOWING_CLOSE ? stock::atan2 ( front.y, front.x ) : 0.0f;

		return stock::normalize ( stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::atan2 ( toward.y, toward.x ) - from ) * twist );

	}

	stock::vector3 above = stock::abs ( front.y ) > 0.99f * stock::sqrt ( stock::dot ( front, front ) ) ? stock::vector3 { 0.0f, 0.0f, 1.0f } : stock::vector3 { 0.0f, 1.0f, 0.0f };

	return stock::normalize ( stock::look_rotation ( toward, up ) * stock::conjugate ( stock::look_rotation ( front, above ) ) * twist );

}

bool play::following_put ( world::world& in, world::entity one, const lathe::follow& how, const world::placed_transform& goal ) {

	world::entity parent = world::hierarchy_parent ( in, one );
	world::placed_transform now = world::transforms_local ( in, one );
	world::placed_transform wanted = parent.valid ( ) ? world::transforms_under ( world::transforms_world ( in, parent ), goal ) : goal;
	world::placed_transform next = now;

	if ( how.place )
		next.position = wanted.position;

	if ( how.turn != lathe::FOLLOW_KEEP )
		next.rotation = wanted.rotation;

	if ( how.size )
		next.scale = wanted.scale;

	if ( next.position == now.position && next.scale == now.scale && next.rotation.x == now.rotation.x && next.rotation.y == now.rotation.y && next.rotation.z == now.rotation.z && next.rotation.w == now.rotation.w )
		return false;

	world::transforms_put ( in, one, next );

	return true;

}

void play::following_hold ( const world::world& in, world::entity one, lathe::follow& how ) {

	bool flat = world::world_has ( in, one, in.types.position_2d );
	world::placed_transform now = world::transforms_world ( in, one );
	world::placed_transform local = world::transforms_local ( in, one );
	stock::vector3 rest = stock::rough ( local.position );
	stock::vector3 size;
	stock::vector3d origin;
	stock::vector3d seen;
	float total = 0.0f;

	how.rest_place = { rest.x, rest.y, rest.z };
	how.rest_turn = { local.rotation.x, local.rotation.y, local.rotation.z, local.rotation.w };
	how.rest_size = { local.scale.x, local.scale.y, local.scale.z };

	for ( int32_t i = 0; i < LATHE_FOLLOW_TARGETS; i++ ) {

		world::entity target = world::cells_link ( in, how.targets [ i ] );

		if ( !target.valid ( ) || !world::transforms_placed ( in, target ) )
			continue;

		world::placed_transform led = world::transforms_world ( in, target );
		stock::quaternion back = stock::conjugate ( stock::normalize ( led.rotation ) );
		stock::vector3 by = stock::relative ( now.position, led.position );
		stock::quaternion twist = stock::normalize ( back * now.rotation );
		float share = stock::max ( 0.0f, how.weights [ i ] );

		if ( how.carried )
			by = stock::rotate ( back, by );

		how.offsets [ i ] = { by.x, by.y, by.z };
		how.twists [ i ] = { twist.x, twist.y, twist.z, twist.w };

		if ( total == 0.0f )
			origin = led.position;

		seen = seen + ( led.position - origin ) * static_cast < double > ( share );
		size = size + led.scale * share;
		total += share;

	}

	if ( total == 0.0f )
		return;

	size = size / total;
	how.sizing = { size.x != 0.0f ? now.scale.x / size.x : 1.0f, size.y != 0.0f ? now.scale.y / size.y : 1.0f, size.z != 0.0f ? now.scale.z / size.z : 1.0f };

	if ( how.turn != lathe::FOLLOW_FACE )
		return;

	stock::vector3 toward = stock::relative ( origin + seen * ( 1.0 / static_cast < double > ( total ) ), now.position );

	how.twists [ 0 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	if ( stock::dot ( toward, toward ) <= FOLLOWING_CLOSE * FOLLOWING_CLOSE )
		return;

	stock::quaternion twist = stock::normalize ( stock::conjugate ( following_facing ( how, toward, flat ) ) * now.rotation );

	how.twists [ 0 ] = { twist.x, twist.y, twist.z, twist.w };

}

bool play::following_leads ( const world::world& in, world::entity target, world::entity one ) {

	stock::list < world::entity > open;
	stock::list < uint8_t > met;

	met.resize ( in.entities.slots.count ( ) );

	for ( uint8_t& mark : met )
		mark = 0;

	open.push ( target );

	while ( !open.empty ( ) ) {

		world::entity at = open.back ( );
		lathe::follow how;

		open.pop ( );

		if ( !at.valid ( ) || met [ static_cast < int32_t > ( at.index ) ] != 0 )
			continue;

		if ( at == one )
			return true;

		met [ static_cast < int32_t > ( at.index ) ] = 1;
		open.push ( world::hierarchy_parent ( in, at ) );

		if ( world::cells_read ( in, at, in.types.follow, how ) )
			for ( const lathe::entity& next : how.targets )
				open.push ( world::cells_link ( in, next ) );

	}

	return false;

}