#include "play/camerawork/pursuing/pursuing.h"
#include "play/camerawork/gathering/gathering.h"
#include "play/camerawork/shots/shots.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/smoothing/smoothing.h"
#include "world/queries/queries.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::pursuing_add ( world::schedule& plan, const world::type_registry* types ) {

	if ( world::schedule_find ( plan, PURSUING_SYSTEM ) >= 0 )
		return;

	const int32_t reads [ 9 ] = { types->tick, types->room_2d, types->gathered_2d, types->parent, types->children, types->rotation, types->scale, types->rotation_2d, types->scale_2d };
	const int32_t writes [ 4 ] = { types->follow_2d, types->gather_2d, types->position, types->position_2d };
	world::system_record made;

	made.name = stock::text ( PURSUING_SYSTEM );
	made.when = world::phase::AFTER_TICK;
	made.run = pursuing_tick;
	made.module = -1;

	for ( int32_t type : reads )
		made.reads.push ( type );

	for ( int32_t type : writes )
		made.writes.push ( type );

	world::schedule_add ( plan, made );
	plan.built = false;

}

void play::pursuing_tick ( world::system_context& context ) {

	world::world& in = *context.in;
	float step = shots_step_of ( in );
	world::query_walk walk;
	world::query_chunk chunk;

	while ( step > 0.0f && world::query_each ( in, in.types.follow_2d, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			pursuing_one ( in, chunk.ids [ r ], step );

}

bool play::pursuing_read ( const world::world& in, world::entity one, lathe::follow_2d& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.follow_2d );

	if ( !cell )
		return false;

	stock::bytes_copy ( &out, cell, sizeof ( out ) );
	out.held = stock::min < uint32_t > ( out.held, LATHE_FOLLOW_ROOMS );

	return true;

}

void play::pursuing_one ( world::world& in, world::entity one, float step ) {

	lathe::follow_2d follow;
	world::entity target;
	stock::vector3d at;

	pursuing_read ( in, one, follow );
	stock::bytes_copy ( &target, &follow.target, 8 );

	if ( !gathering_aim ( in, one, step, at ) ) {

		if ( !world::transforms_placed ( in, target ) )
			return;

		at = world::transforms_world ( in, target ).position;

	}

	stock::vector3d eye = world::transforms_world ( in, one ).position;
	double x = at.x + follow.offset.x;
	double y = at.y + follow.offset.y;
	float moved_x = static_cast < float > ( x - eye.x ) - follow.seen.x;
	float moved_y = static_cast < float > ( y - eye.y ) - follow.seen.y;

	if ( follow.held == 0 || ( follow.leap > 0.0f && moved_x * moved_x + moved_y * moved_y > follow.leap * follow.leap ) ) {

		eye.x = x;
		eye.y = y;
		follow.drift = lathe::vector2 ( );
		follow.held = 0;

	} else {

		float share = follow.settle > 0.0f ? 1.0f - stock::exp ( -PURSUING_CATCH * step / follow.settle ) : 1.0f;

		follow.drift.x += ( moved_x / step - follow.drift.x ) * share;
		follow.drift.y += ( moved_y / step - follow.drift.y ) * share;

		float away_x = static_cast < float > ( x - eye.x ) + follow.drift.x * follow.ahead;
		float away_y = static_cast < float > ( y - eye.y ) + follow.drift.y * follow.ahead;
		float free_x = stock::max ( follow.box.x, 0.0f ) * 0.5f;
		float free_y = stock::max ( follow.box.y, 0.0f ) * 0.5f;

		eye.x += ( away_x - stock::clamp ( away_x, -free_x, free_x ) ) * share;
		eye.y += ( away_y - stock::clamp ( away_y, -free_y, free_y ) ) * share;

	}

	follow.seen = { static_cast < float > ( x - eye.x ), static_cast < float > ( y - eye.y ) };
	pursuing_enter ( follow, pursuing_room ( in, at.x, at.y ) );

	float ease = pursuing_ease ( in, follow );

	follow.passed = ease > step ? stock::min ( follow.passed + step / ease, 1.0f ) : 1.0f;
	pursuing_place ( in, one, eye.x, eye.y );
	stock::bytes_copy ( world::world_write ( in, one, in.types.follow_2d ), &follow, sizeof ( follow ) );

}

void play::pursuing_place ( world::world& in, world::entity one, double x, double y ) {

	world::entity above = world::hierarchy_parent ( in, one );
	int32_t type = world::world_has ( in, one, in.types.position_2d ) ? in.types.position_2d : in.types.position;
	double local [ 2 ] = { x, y };

	if ( above.valid ( ) ) {

		world::placed_transform parent = world::transforms_world ( in, above );
		stock::vector3 offset = stock::rotate ( stock::conjugate ( parent.rotation ), stock::vector3 { static_cast < float > ( x - parent.position.x ), static_cast < float > ( y - parent.position.y ), 0.0f } );

		local [ 0 ] = offset.x / ( parent.scale.x != 0.0f ? parent.scale.x : 1.0f );
		local [ 1 ] = offset.y / ( parent.scale.y != 0.0f ? parent.scale.y : 1.0f );

	}

	uint8_t* cell = world::world_write ( in, one, type );

	if ( cell )
		stock::bytes_copy ( cell, local, 16 );

}

lathe::entity play::pursuing_room ( world::world& in, double x, double y ) {

	lathe::entity best;
	world::query_walk walk;
	world::query_chunk chunk;
	double smallest = 0.0;
	uint64_t lowest = 0;

	while ( world::query_each ( in, in.types.room_2d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::entity one = { chunk.ids [ r ].index, chunk.ids [ r ].generation };
			world::placed_transform placed;
			lathe::room_2d room;

			pursuing_room_read ( in, one, placed, room );

			if ( stock::abs ( x - placed.position.x ) * 2.0 > room.size.x || stock::abs ( y - placed.position.y ) * 2.0 > room.size.y )
				continue;

			double area = static_cast < double > ( room.size.x ) * room.size.y;
			uint64_t key = world::scene_key ( in, chunk.ids [ r ] );

			if ( best.valid ( ) && ( area > smallest || ( area == smallest && key >= lowest ) ) )
				continue;

			best = one;
			smallest = area;
			lowest = key;

		}

	}

	return best;

}

bool play::pursuing_room_read ( const world::world& in, lathe::entity which, world::placed_transform& placed, lathe::room_2d& out ) {

	world::entity one = { which.index, which.generation };
	const uint8_t* cell = world::world_read ( in, one, in.types.room_2d );

	if ( !cell )
		return false;

	placed = world::smoothing_place ( in, one );
	stock::bytes_copy ( &out, cell, sizeof ( out ) );
	out.size.x = stock::abs ( out.size.x * placed.scale.x );
	out.size.y = stock::abs ( out.size.y * placed.scale.y );

	return true;

}

void play::pursuing_enter ( lathe::follow_2d& follow, lathe::entity room ) {

	if ( follow.held > 0 && follow.rooms [ follow.held - 1 ] == room )
		return;

	float gone = shots_ease ( follow.passed );
	float entered = 0.0f;
	uint32_t kept = 0;
	uint32_t least = 0;

	for ( uint32_t i = 0; i < follow.held; i++ ) {

		float share = follow.shares [ i ] * ( 1.0f - gone ) + ( i == follow.held - 1 ? gone : 0.0f );

		if ( follow.rooms [ i ] == room )
			entered = share;
		else if ( share > 0.0f ) {

			follow.rooms [ kept ] = follow.rooms [ i ];
			follow.shares [ kept ] = share;
			least = share < follow.shares [ least ] ? kept : least;
			kept++;

		}

	}

	if ( kept == LATHE_FOLLOW_ROOMS ) {

		entered += follow.shares [ least ];
		kept--;

		for ( uint32_t i = least; i < kept; i++ ) {

			follow.rooms [ i ] = follow.rooms [ i + 1 ];
			follow.shares [ i ] = follow.shares [ i + 1 ];

		}

	}

	follow.passed = follow.held > 0 ? 0.0f : 1.0f;
	follow.rooms [ kept ] = room;
	follow.shares [ kept ] = entered;
	follow.held = kept + 1;

}

float play::pursuing_ease ( const world::world& in, const lathe::follow_2d& follow ) {

	world::placed_transform placed;
	lathe::room_2d room;

	for ( uint32_t i = follow.held; i > 0; i-- )
		if ( pursuing_room_read ( in, follow.rooms [ i - 1 ], placed, room ) )
			return room.ease;

	return 0.0f;

}

void play::pursuing_keep_in ( const world::world& in, lathe::entity which, double half_x, double half_y, double& x, double& y ) {

	world::placed_transform placed;
	lathe::room_2d room;

	if ( !pursuing_room_read ( in, which, placed, room ) )
		return;

	double free_x = stock::max ( room.size.x * 0.5 - half_x, 0.0 );
	double free_y = stock::max ( room.size.y * 0.5 - half_y, 0.0 );

	x = stock::clamp ( x, placed.position.x - free_x, placed.position.x + free_x );
	y = stock::clamp ( y, placed.position.y - free_y, placed.position.y + free_y );

}

void play::pursuing_frame ( const world::world& in, world::entity one, double half_x, double half_y, double& x, double& y ) {

	lathe::follow_2d follow;

	if ( !pursuing_read ( in, one, follow ) )
		return;

	double gone = shots_ease ( shots_passed_seen ( in, follow.passed, pursuing_ease ( in, follow ) ) );
	double moved_x = 0.0;
	double moved_y = 0.0;

	for ( uint32_t i = 0; i < follow.held; i++ ) {

		double kept_x = x;
		double kept_y = y;
		double share = follow.shares [ i ] * ( 1.0 - gone ) + ( i == follow.held - 1 ? gone : 0.0 );

		pursuing_keep_in ( in, follow.rooms [ i ], half_x, half_y, kept_x, kept_y );
		moved_x += ( kept_x - x ) * share;
		moved_y += ( kept_y - y ) * share;

	}

	x += moved_x;
	y += moved_y;

}